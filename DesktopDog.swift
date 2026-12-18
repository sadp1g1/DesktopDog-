import AppKit

enum Config {
    static let walkSpeed: CGFloat = 45
    static let runSpeed: CGFloat = 190
    static let gravity: CGFloat = 1800
    static let dockSnapDistance: CGFloat = 40
    static let spriteW = 60
    static let spriteH = 36
    static let padX = 8
    static let padTop = 20
    static let headroom = 12
    static let canvasW = spriteW + padX * 2
    static let canvasH = spriteH + padTop
}

typealias Palette = [Character: UInt32]

struct Layer {
    let x: Int
    let y: Int
    let rows: [[Character]]

    init(x: Int, y: Int, _ art: String) {
        self.x = x
        self.y = y
        self.rows = art.split(separator: "\n").map { Array($0) }
    }
}

struct Frame {
    let body: Layer
    let head: String
    let headX: Int
    let headY: Int
    let showsNeck: Bool
}

enum Neck { case collar, bandana, ribbon }

struct Dog {
    let id: String
    let name: String
    let palette: Palette
    let heads: [String: Layer]
    let necks: [Neck: Layer]
    let straps: Layer
    let hatY: Int
    let frames: [String: [Frame]]
}

struct Hat {
    let id: String
    let name: String
    let layers: [Layer]
    let palette: Palette
    let neck: Neck
    let hidesEars: Bool
}

struct Canvas {
    var pixels = [UInt8](repeating: 0, count: Config.canvasW * Config.canvasH * 4)

    mutating func draw(_ layer: Layer, _ palette: Palette, x: Int = 0, y: Int = 0) {
        for (j, row) in layer.rows.enumerated() {
            let py = y + layer.y + j + Config.padTop
            guard py >= 0 && py < Config.canvasH else { continue }
            for (i, symbol) in row.enumerated() {
                let px = x + layer.x + i + Config.padX
                guard px >= 0 && px < Config.canvasW, let color = palette[symbol] else { continue }
                let k = (py * Config.canvasW + px) * 4
                pixels[k] = UInt8((color >> 16) & 0xFF)
                pixels[k + 1] = UInt8((color >> 8) & 0xFF)
                pixels[k + 2] = UInt8(color & 0xFF)
                pixels[k + 3] = 255
            }
        }
    }

    func makeImage() -> CGImage {
        let provider = CGDataProvider(data: Data(pixels) as CFData)!
        return CGImage(width: Config.canvasW, height: Config.canvasH,
                       bitsPerComponent: 8, bitsPerPixel: 32,
                       bytesPerRow: Config.canvasW * 4,
                       space: CGColorSpace(name: CGColorSpace.sRGB)!,
                       bitmapInfo: CGBitmapInfo(rawValue: CGImageAlphaInfo.premultipliedLast.rawValue),
                       provider: provider, decode: nil, shouldInterpolate: false,
                       intent: .defaultIntent)!
    }
}

func render(_ frame: Frame, dog: Dog, hat: Hat, hatFrame: Int) -> CGImage {
    var canvas = Canvas()
    canvas.draw(frame.body, dog.palette)
    if frame.showsNeck {
        canvas.draw(dog.necks[hat.neck]!, dog.palette, x: frame.headX, y: frame.headY)
    }
    let bareHead = hat.hidesEars ? dog.heads[frame.head + "Hat"] : nil
    canvas.draw(bareHead ?? dog.heads[frame.head]!, dog.palette, x: frame.headX, y: frame.headY)
    if hat.neck == .ribbon {
        canvas.draw(dog.straps, dog.palette, x: frame.headX, y: frame.headY)
    }
    if !hat.layers.isEmpty {
        canvas.draw(hat.layers[hatFrame], hat.palette, x: frame.headX, y: frame.headY + dog.hatY)
    }
    return canvas.makeImage()
}

final class PetView: NSView {
    weak var pet: Pet?
    private var grabOffset = NSPoint.zero
    private var grabStart = NSPoint.zero
    private var dragged = false

    override func acceptsFirstMouse(for event: NSEvent?) -> Bool { true }

    override func draw(_ dirtyRect: NSRect) {
        guard let pet = pet, let ctx = NSGraphicsContext.current?.cgContext else { return }
        ctx.clear(bounds)
        let s = pet.scale
        let rect = CGRect(x: 0, y: 0, width: CGFloat(Config.canvasW) * s,
                          height: CGFloat(Config.canvasH) * s)
        ctx.interpolationQuality = .none
        ctx.saveGState()
        if !pet.facingRight {
            ctx.translateBy(x: rect.width, y: 0)
            ctx.scaleBy(x: -1, y: 1)
        }
        ctx.draw(pet.currentImage, in: rect)
        ctx.restoreGState()

        guard let symbol = pet.floatingSymbol else { return }
        let p = pet.floatingProgress
        let color = symbol == "z" ? NSColor.white : NSColor.systemPink
        let shadow = NSShadow()
        shadow.shadowColor = NSColor.black.withAlphaComponent(0.5 * (1 - p))
        shadow.shadowBlurRadius = 2
        let text = NSAttributedString(string: symbol, attributes: [
            .font: NSFont.boldSystemFont(ofSize: 7 * s),
            .foregroundColor: color.withAlphaComponent(1 - p),
            .shadow: shadow,
        ])
        let anchor = pet.headTop
        let x = pet.facingRight ? anchor.x : rect.width - anchor.x
        text.draw(at: NSPoint(x: x - text.size().width / 2, y: anchor.y + p * 8 * s))
    }

    override func mouseDown(with event: NSEvent) {
        guard let window = window else { return }
        let mouse = NSEvent.mouseLocation
        grabStart = mouse
        grabOffset = NSPoint(x: mouse.x - window.frame.minX, y: mouse.y - window.frame.minY)
        dragged = false
    }

    override func mouseDragged(with event: NSEvent) {
        let mouse = NSEvent.mouseLocation
        if !dragged && hypot(mouse.x - grabStart.x, mouse.y - grabStart.y) < 4 { return }
        dragged = true
        pet?.hold(windowOrigin: NSPoint(x: mouse.x - grabOffset.x, y: mouse.y - grabOffset.y))
    }

    override func mouseUp(with event: NSEvent) {
        if dragged { pet?.drop() } else { pet?.pet() }
    }

    override func rightMouseDown(with event: NSEvent) {
        guard let menu = pet?.menu else { return }
        NSMenu.popUpContextMenu(menu, with: event, for: self)
    }
}

@MainActor
final class Pet: NSObject {
    enum State { case sit, happy, sleep, walk, run, held, fall }

    private let window: NSPanel
    private let view = PetView()
    private let defaults = UserDefaults.standard
    private var imageCache: [String: CGImage] = [:]
    private var timer: Timer?
    private var lastTick = ProcessInfo.processInfo.systemUptime

    private var dog = Art.dogs[0]
    private var hat = Art.hats[0]
    private var state: State = .sit
    private var stateTime: TimeInterval = 0
    private var stateLimit: TimeInterval = 3
    private var position = NSPoint.zero
    private var targetX: CGFloat = 0
    private var fallSpeed: CGFloat = 0
    private var perched = false
    private var runAfterLanding = false

    private(set) var scale: CGFloat = 3
    private(set) var facingRight = true
    private(set) var floatingSymbol: String?
    private(set) var floatingProgress: CGFloat = 0

    let menu = NSMenu()
    private let dogMenu = NSMenu()
    private let hatMenu = NSMenu()
    private let sizeMenu = NSMenu()

    private var width: CGFloat { CGFloat(Config.spriteW) * scale }
    private var height: CGFloat { CGFloat(Config.spriteH) * scale }
    private var windowOrigin: NSPoint {
        NSPoint(x: position.x - CGFloat(Config.padX) * scale, y: position.y)
    }

    override init() {
        window = NSPanel(contentRect: .zero, styleMask: [.borderless, .nonactivatingPanel],
                         backing: .buffered, defer: false)
        super.init()

        if let saved = Art.dogs.first(where: { $0.id == defaults.string(forKey: "dog") }) {
            dog = saved
        }
        if let saved = Art.hats.first(where: { $0.id == defaults.string(forKey: "hat") }) {
            hat = saved
        }
        let savedSize = defaults.integer(forKey: "size")
        if [2, 3, 5].contains(savedSize) { scale = CGFloat(savedSize) }

        window.isOpaque = false
        window.backgroundColor = .clear
        window.hasShadow = false
        window.level = .statusBar
        window.hidesOnDeactivate = false
        window.collectionBehavior = [.canJoinAllSpaces, .stationary, .fullScreenAuxiliary]
        view.pet = self
        window.contentView = view

        buildMenu()
        let area = currentArea()
        position = NSPoint(x: area.midX - width / 2, y: area.minY + 250)
        resizeWindow()
        window.orderFrontRegardless()
        change(to: .fall)
    }

    private func currentArea() -> NSRect {
        let center = NSPoint(x: position.x + width / 2, y: position.y + 10)
        let screen = NSScreen.screens.first { $0.frame.contains(center) }
            ?? NSScreen.main ?? NSScreen.screens.first
        return screen?.visibleFrame ?? NSRect(x: 0, y: 0, width: 1200, height: 800)
    }

    private func resizeWindow() {
        let size = NSSize(width: CGFloat(Config.canvasW) * scale,
                          height: CGFloat(Config.canvasH + Config.headroom) * scale)
        window.setFrame(NSRect(origin: windowOrigin, size: size), display: true)
    }

    private var currentFrame: (name: String, index: Int) {
        switch state {
        case .walk: return pick("walk", fps: 7)
        case .run: return pick("run", fps: 14)
        case .sleep: return pick("sleep", fps: 0.8)
        case .happy: return pick("happy", fps: 10)
        case .held, .fall: return pick("held", fps: 1)
        case .sit:
            if stateTime.truncatingRemainder(dividingBy: 3.5) > 3.3 { return pick("blink", fps: 1) }
            let excited = stateTime.truncatingRemainder(dividingBy: 7) > 4
            return excited ? pick("pant", fps: 5) : pick("sit", fps: 2.5)
        }
    }

    private func pick(_ name: String, fps: Double) -> (name: String, index: Int) {
        let count = dog.frames[name]!.count
        return (name, Int(stateTime * fps) % count)
    }

    private var hatFrame: Int {
        guard hat.layers.count > 1 else { return 0 }
        switch state {
        case .walk, .run, .fall, .happy: return Int(stateTime * 12) % hat.layers.count
        case .sit, .sleep, .held: return 0
        }
    }

    var currentImage: CGImage {
        let current = currentFrame
        let spin = hatFrame
        let key = "\(current.name)\(current.index)-\(spin)"
        if let cached = imageCache[key] { return cached }
        let image = render(dog.frames[current.name]![current.index], dog: dog, hat: hat, hatFrame: spin)
        imageCache[key] = image
        return image
    }

    var headTop: NSPoint {
        let current = currentFrame
        let frame = dog.frames[current.name]![current.index]
        let hatTop = hat.layers.first.map { $0.y + dog.hatY } ?? 0
        let top = frame.headY + min(hatTop, 0)
        return NSPoint(x: CGFloat(frame.headX + Config.padX) * scale,
                       y: CGFloat(Config.spriteH - top) * scale)
    }

    private func change(to newState: State, for duration: TimeInterval = .infinity) {
        state = newState
        stateTime = 0
        stateLimit = duration
        if newState == .fall { fallSpeed = 0 }
        if newState != .happy { floatingSymbol = nil }

        switch newState {
        case .walk, .run, .fall: startTimer(fps: 60)
        case .happy: startTimer(fps: 30)
        case .sit, .sleep, .held: startTimer(fps: 10)
        }
        lastTick = ProcessInfo.processInfo.systemUptime
        view.needsDisplay = true
    }

    private func startTimer(fps: Double) {
        timer?.invalidate()
        let newTimer = Timer(timeInterval: 1 / fps, target: self, selector: #selector(tick),
                             userInfo: nil, repeats: true)
        RunLoop.main.add(newTimer, forMode: .common)
        timer = newTimer
    }

    @objc private func tick() {
        let now = ProcessInfo.processInfo.systemUptime
        let dt = min(now - lastTick, 0.2)
        lastTick = now
        stateTime += dt
        let area = currentArea()

        switch state {
        case .walk, .run:
            let speed = state == .run ? Config.runSpeed : Config.walkSpeed
            let distance = targetX - position.x
            let step = speed * CGFloat(dt)
            facingRight = distance >= 0
            position.y = area.minY
            if abs(distance) <= step {
                position.x = targetX
                change(to: .sit, for: .random(in: 3...8))
            } else {
                position.x += distance > 0 ? step : -step
            }
        case .fall:
            fallSpeed += Config.gravity * CGFloat(dt)
            position.y -= fallSpeed * CGFloat(dt)
            if position.y <= area.minY {
                position.y = area.minY
                position.x = clampX(position.x, in: area)
                change(to: .sit, for: 2)
                if runAfterLanding {
                    runAfterLanding = false
                    runToMouse()
                }
            }
        case .sit:
            settle(in: area)
            lookAtMouse()
        case .sleep:
            settle(in: area)
            floatingSymbol = "z"
            floatingProgress = CGFloat(stateTime.truncatingRemainder(dividingBy: 2.5) / 2.5)
        case .happy:
            settle(in: area)
            floatingProgress = CGFloat(min(stateTime / stateLimit, 1))
        case .held:
            break
        }

        if stateTime > stateLimit { chooseNextAction(in: area) }
        window.setFrameOrigin(windowOrigin)
        view.needsDisplay = true
    }

    private func settle(in area: NSRect) {
        position.x = clampX(position.x, in: area)
        if perched {
            position.y = min(max(position.y, area.minY), max(area.minY, area.maxY - height))
        } else {
            position.y = area.minY
        }
    }

    private func clampX(_ x: CGFloat, in area: NSRect) -> CGFloat {
        min(max(x, area.minX), max(area.minX, area.maxX - width))
    }

    private func lookAtMouse() {
        let dx = NSEvent.mouseLocation.x - (position.x + width / 2)
        if abs(dx) > width / 2 { facingRight = dx > 0 }
    }

    private func chooseNextAction(in area: NSRect) {
        let roll = Int.random(in: 0..<100)
        if perched {
            if roll < 25 {
                change(to: .sleep, for: .random(in: 15...40))
            } else {
                change(to: .sit, for: .random(in: 5...12))
            }
            return
        }
        switch roll {
        case 0..<50:
            go(to: .random(in: area.minX...area.maxX), state: .walk, in: area)
        case 50..<65:
            runToMouse()
        case 65..<80:
            change(to: .sleep, for: .random(in: 15...40))
        default:
            change(to: .sit, for: .random(in: 3...8))
        }
    }

    private func go(to x: CGFloat, state: State, in area: NSRect) {
        targetX = clampX(x, in: area)
        change(to: state)
    }

    func pet() {
        guard state != .fall else { return }
        celebrate()
    }

    private func celebrate() {
        change(to: .happy, for: 1.6)
        floatingSymbol = "♥"
        floatingProgress = 0
    }

    func hold(windowOrigin origin: NSPoint) {
        if state != .held { change(to: .held) }
        runAfterLanding = false
        position = NSPoint(x: origin.x + CGFloat(Config.padX) * scale, y: origin.y)
        window.setFrameOrigin(origin)
    }

    func drop() {
        let area = currentArea()
        if position.y <= area.minY + Config.dockSnapDistance {
            perched = false
            change(to: .fall)
        } else {
            perched = true
            change(to: .sit, for: 6)
        }
    }

    @objc private func returnToDock() {
        guard perched else { return }
        perched = false
        change(to: .fall)
    }

    @objc private func runToMouse() {
        if state == .fall || perched {
            runAfterLanding = true
            if perched { returnToDock() }
            return
        }
        go(to: NSEvent.mouseLocation.x - width / 2, state: .run, in: currentArea())
    }

    @objc private func toggleSleep() {
        guard state != .fall else { return }
        if state == .sleep { change(to: .sit, for: 4) } else { change(to: .sleep, for: 600) }
    }

    @objc private func setDog(_ sender: NSMenuItem) {
        dog = Art.dogs[sender.tag]
        defaults.set(dog.id, forKey: "dog")
        appearanceChanged()
    }

    @objc private func setHat(_ sender: NSMenuItem) {
        hat = Art.hats[sender.tag]
        defaults.set(hat.id, forKey: "hat")
        appearanceChanged()
    }

    @objc private func setSize(_ sender: NSMenuItem) {
        scale = CGFloat(sender.tag)
        defaults.set(sender.tag, forKey: "size")
        appearanceChanged()
    }

    private func appearanceChanged() {
        imageCache.removeAll()
        let area = currentArea()
        position.x = clampX(position.x, in: area)
        targetX = clampX(targetX, in: area)
        resizeWindow()
        updateCheckmarks()
        view.needsDisplay = true
    }

    private func updateCheckmarks() {
        for item in dogMenu.items {
            item.state = Art.dogs[item.tag].id == dog.id ? .on : .off
        }
        for item in hatMenu.items {
            item.state = Art.hats[item.tag].id == hat.id ? .on : .off
        }
        for item in sizeMenu.items {
            item.state = item.tag == Int(scale) ? .on : .off
        }
    }

    private func addItem(_ title: String, _ action: Selector, to target: NSMenu, tag: Int = 0) {
        let item = NSMenuItem(title: title, action: action, keyEquivalent: "")
        item.target = self
        item.tag = tag
        target.addItem(item)
    }

    private func addSubmenu(_ title: String, _ submenu: NSMenu) {
        let item = NSMenuItem(title: title, action: nil, keyEquivalent: "")
        item.submenu = submenu
        menu.addItem(item)
    }

    private func buildMenu() {
        addItem("Return to Dock", #selector(returnToDock), to: menu)
        addItem("Call to cursor", #selector(runToMouse), to: menu)
        addItem("Sleep / wake up", #selector(toggleSleep), to: menu)
        menu.addItem(.separator())

        for (index, option) in Art.dogs.enumerated() {
            addItem(option.name, #selector(setDog(_:)), to: dogMenu, tag: index)
        }
        for (index, option) in Art.hats.enumerated() {
            addItem(option.name, #selector(setHat(_:)), to: hatMenu, tag: index)
        }
        addItem("Small", #selector(setSize(_:)), to: sizeMenu, tag: 2)
        addItem("Medium", #selector(setSize(_:)), to: sizeMenu, tag: 3)
        addItem("Large", #selector(setSize(_:)), to: sizeMenu, tag: 5)
        addSubmenu("Dog", dogMenu)
        addSubmenu("Hat", hatMenu)
        addSubmenu("Size", sizeMenu)
        updateCheckmarks()

        menu.addItem(.separator())
        menu.addItem(NSMenuItem(title: "Quit", action: #selector(NSApplication.terminate(_:)),
                                keyEquivalent: "q"))
    }
}

enum Art {
    static let dachshundHeadOpen = Layer(x: -8, y: 0, """
        .....kkkkkkkk...........
        ...kkggggggggkk.........
        ..kggggggggggggk........
        .kggggggggggiiggk.......
        .kgkkkkggggihhigk.......
        kkdddddkgggihuigggkk....
        kddddddkgggiuuiggggkkk..
        kdddddddkgggiigggggggkbk
        kdddddddkgggggwwwwwwwbbk
        kdddddddkggwwwwwwwwwwwk.
        kdddddddkgwwwwwwbbbbbk..
        kdddddddkggwwwwwwwwwk...
        kddddddkkkkwwwwkkkkk....
        kddddddk...kkkk.........
        .kddddk.................
        ..kkkk..................
        """)

    static let dachshundHeadClosed = Layer(x: -8, y: 0, """
        .....kkkkkkkk...........
        ...kkggggggggkk.........
        ..kggggggggggggk........
        .kggggggggggwwggk.......
        .kgkkkkgggggggggk.......
        kkdddddkggggggggggkk....
        kddddddkgggiggiggggkkk..
        kdddddddkgggiigggggggkbk
        kdddddddkgggggwwwwwwwbbk
        kdddddddkggwwwwwwwwwwwk.
        kdddddddkgwwwwwwbbbbbk..
        kdddddddkggwwwwwwwwwk...
        kddddddkkkkwwwwkkkkk....
        kddddddk...kkkk.........
        .kddddk.................
        ..kkkk..................
        """)

    static let dachshundHeadHappy = Layer(x: -8, y: 0, """
        .....kkkkkkkk...........
        ...kkggggggggkk.........
        ..kggggggggggggk........
        .kggggggggggwwggk.......
        .kgkkkkgggggggggk.......
        kkdddddkggggiiggggkk....
        kddddddkgggiggiggggkkk..
        kdddddddkggggggggggggkbk
        kdddddddkgggggwwwwwwwbbk
        kdddddddkggwwwwwwwwwwwk.
        kdddddddkgwwwwwwbbbbbk..
        kdddddddkggwwkppkwwwk...
        kddddddkkkkwwkpokkkk....
        kddddddk...kkkppk.......
        .kddddk.......kk........
        ..kkkk..................
        """)

    static let dachshundHeadPant = Layer(x: -8, y: 0, """
        .....kkkkkkkk...........
        ...kkggggggggkk.........
        ..kggggggggggggk........
        .kggggggggggiiggk.......
        .kgkkkkggggihhigk.......
        kkdddddkgggihuigggkk....
        kddddddkgggiuuiggggkkk..
        kdddddddkgggiigggggggkbk
        kdddddddkgggggwwwwwwwbbk
        kdddddddkggwwwwwwwwwwwk.
        kdddddddkgwwwwwwbbbbbk..
        kdddddddkggwwkppkwwwk...
        kddddddkkkkwwkpokkkk....
        kddddddk...kkkppk.......
        .kddddk.......kk........
        ..kkkk..................
        """)

    static let dachshundCollar = Layer(x: -6, y: 11, """
        .kkkkkkkkkkkkk.
        kccccccccccccck
        kcccccckkccccck
        .kkkkkkyykkkkk.
        ......kyyk.....
        .......kk......
        """)

    static let dachshundBandana = Layer(x: -6, y: 11, """
        .kkkkkkkkkkkkk.
        krrrrrrrrrrrrrk
        krrrRrrrrRrrrrk
        .krrrrrrrrrrrk.
        ..krrrrRrrRrk..
        ...krRrrrrrk...
        ....krrrrrk....
        .....krrrk.....
        ......krk......
        .......k.......
        """)

    static let dachshundRibbon = Layer(x: -3, y: 12, """
        .kkk.kkk.
        kvvvkvvvk
        kvVvvvVvk
        .kkvvvkk.
        .kvvkvvk.
        .kvVkVvk.
        kvvk.kvvk
        .kk...kk.
        """)

    static let dachshundStraps = Layer(x: -1, y: 0, """
        .kk.
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        .kk.
        """)

    static let dachshundBodyWalk0 = Layer(x: 0, y: 9, """
        ..k...........................................
        .kgk..........................................
        .kgk..........................................
        kgggk.........................................
        kgggk.........................................
        kgggk.........................................
        kgggk................................k........
        kgggk..............................kkgkk......
        .kgggk............................kgggggk.....
        .kgggk..kkkkkkkkkkkkkkkkkkkkkkkkkkgggggggk....
        ..kggkkkgggggggggggggggggggggggggkgggggggwk...
        ..kgkgggggggggggggggggggggggggggkggggggggwwk..
        ..kkgggggggggggggggggggggggggggggkgggggggwwkk.
        ...kggggggggggggggggggggggggggggggkkkkkkkkkgk.
        ...kgggggggggggggggggggggggggggggggggggggggkwk
        ..kgggggggggggggggggggggggggggggggggggggwwwwkk
        ...kggggggggggggggggggggggggggggggggggggwwwkwk
        ...kggggggggggggggggggggggggggggggggggggwwwwk.
        ...kkggggkggggggggggggggggggggggggggggkggggkkk
        ....kggggkggggggggggggggggggggggggggggkggggkdk
        ....kggggkggggggggggggggggggggggggggggkggggkdk
        ....kggggkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkggggkdk
        ....kggggkdddk........................kggggkdk
        ....kggggkwwwk........................kggggkwk
        ....kwwwwkwwk.........................kwwwwkk.
        .....kwwk.kk...........................kwwkk..
        ......kk................................kk....
        """)

    static let dachshundBodyWalk1 = Layer(x: 1, y: 8, """
        ....k........................................
        ...kgk.......................................
        ..kggk.......................................
        ..kggk.......................................
        .kggk........................................
        .kggk........................................
        kgggk........................................
        kgggk...............................k........
        .kgggk............................kkgkk......
        .kgggk.kkkkkkkkkkkkkkkkkkkkkkkkkkkgggggk.....
        .kggkkkgggggggggggggggggggggggggkgggggggkk...
        .kgkggggggggggggggggggggggggggggkgggggggwkk..
        ..kggggggggggggggggggggggggggggkggggggggwwkk.
        ..kgggggggggggggggggggggggggggggkkkkkkkkkkgk.
        ..kgggggggggggggggggggggggggggggggggggggggkwk
        .kgggggggggggggggggggggggggggggggggggggwwwwkk
        ..kggggggggggggggggggggggggggggggggggggwwwkwk
        ..kggggggggggggggggggggggggggggggggggggwwwwk.
        .kggggkggggggggggggggggggggggggggggggggkggggk
        .kggggkggggggggggggggggggggggggggggggggkggggk
        .kggggkggggggggggggggggggggggggggggggggkggggk
        .kggggkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkggggk
        .kggggk..kddddk......................kdkggggk
        .kggggk..kddddk......................kdkggggk
        .kggggk..kddddk......................kdkggggk
        .kwwwwk..kwwwwk......................kwkwwwwk
        ..kwwk....kwwk........................kwkwwk.
        ...kk......kk..........................kkkk..
        """)

    static let dachshundBodyWalk2 = Layer(x: 0, y: 9, """
        ..k...........................................
        .kgk..........................................
        .kgk..........................................
        kgggk.........................................
        kgggk.........................................
        kgggk.........................................
        kgggk................................k........
        kgggk..............................kkgkk......
        .kgggk............................kgggggk.....
        .kgggk..kkkkkkkkkkkkkkkkkkkkkkkkkkgggggggk....
        ..kggkkkgggggggggggggggggggggggggkgggggggwk...
        ..kgkgggggggggggggggggggggggggggkggggggggwwk..
        ..kkgggggggggggggggggggggggggggggkgggggggwwkk.
        ...kggggggggggggggggggggggggggggggkkkkkkkkkgk.
        ...kgggggggggggggggggggggggggggggggggggggggkwk
        ..kgggggggggggggggggggggggggggggggggggggwwwwkk
        ...kggggggggggggggggggggggggggggggggggggwwwkwk
        ...kggggggggggggggggggggggggggggggggggggwwwwk.
        ...kkggggkggggggggggggggggggggggggggggkggggkkk
        ....kggggkggggggggggggggggggggggggggggkggggkdk
        ....kggggkggggggggggggggggggggggggggggkggggkdk
        ....kggggkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkggggkdk
        ....kggggkdddk........................kggggkdk
        ....kwwwwkdddk........................kwwwwkdk
        .....kwwkwwwwk.........................kwwkwwk
        ......kk.kwwk...........................kkwwk.
        ..........kk..............................kk..
        """)

    static let dachshundBodyWalk3 = Layer(x: -2, y: 9, """
        .k................................................
        kgk...............................................
        kggk..............................................
        kggk..............................................
        .kggk.............................................
        .kggk.............................................
        .kgggk.................................k..........
        ..kgggk..............................kkgkk........
        ..kggggk..kkkkkkkkkkkkkkkkkkkkkkkkkkkgggggk.......
        ...kgggkkkgggggggggggggggggggggggggkgggggggkk.....
        ...kggkggggggggggggggggggggggggggggkgggggggwkk....
        ....kkggggggggggggggggggggggggggggkggggggggwwkk...
        .....kgggggggggggggggggggggggggggggkkkkkkkkkkgk...
        .....kgggggggggggggggggggggggggggggggggggggggkwk..
        ....kgggggggggggggggggggggggggggggggggggggwwwwkk..
        .....kggggggggggggggggggggggggggggggggggggwwwkwk..
        .....kggggggggggggggggggggggggggggggggggggwwwwkdk.
        .....kggkggggkggggggggggggggggggggggggkggggkwwkddk
        ......kgkggggkggggggggggggggggggggggggkggggkwkdddk
        .......kkggggkggggggggggggggggggggggggkggggkkddddk
        ........kggggkkkkkkkkkkkkkkkkkkkkkkkkkkggggkkddddk
        ........kggggk........................kggggkkddddk
        ........kggggk........................kggggkkddddk
        ........kggggk........................kggggkkddddk
        ........kwwwwk........................kwwwwkkwwwwk
        .........kwwk..........................kwwk..kwwk.
        ..........kk............................kk....kk..
        """)

    static let dachshundBodySit0 = Layer(x: 2, y: 14, """
        ...........................kkkkk....
        ..........................kgggggk...
        .........................kgggggggk..
        .......................kkgggwwwwwgk.
        .....................kkggggwwwwwwwgk
        ..................kkkggggggwwwwwwwgk
        .k.............kkkgggggggggwwwwwwwgk
        kgk........kkkkgggggggggggwwwwwwwwwk
        kggk.....kkgggggggggggggggwwwwwwwwwk
        kggk....kgggggggggggggggggwwwwwwwwwk
        .kggk..kggggggggggggggggggwwwwwwwwwk
        .kggk.kgggggggggggggggggggwwwwwwwwwk
        .kgggkkgggggggggdddggggggkggkwwkggkk
        ..kgggkggggggggggggdggggkggggkkggggk
        ..kggkggggggggggggggdgggkggggkkggggk
        ...kggkgggggggggggggggggkggggkkggggk
        ...kggkggggggggggggggdggkggggkkggggk
        ....kgkgggggggggkkkkkkggkggggkkggggk
        .....kgkgggggggkwwwwwwkgkggggkkggggk
        .....kggkgggggkwwwwwwwwkkwwwwkkwwwwk
        ......kkkkkggggkwwwwwwkggkwwkggkwwk.
        ...........kkkkkkkkkkkkkkkkkkkkkkk..
        """)

    static let dachshundBodySit1 = Layer(x: 4, y: 14, """
        .........................kkkkk....
        ........................kgggggk...
        .......................kgggggggk..
        .....................kkgggwwwwwgk.
        ...................kkggggwwwwwwwgk
        ..k.............kkkggggggwwwwwwwgk
        .kgk.........kkkgggggggggwwwwwwwgk
        .kgk.....kkkkgggggggggggwwwwwwwwwk
        kgggk..kkgggggggggggggggwwwwwwwwwk
        kgggk.kgggggggggggggggggwwwwwwwwwk
        kgggkkggggggggggggggggggwwwwwwwwwk
        kgggkgggggggggggggggggggwwwwwwwwwk
        kgggkgggggggggdddggggggkggkwwkggkk
        .kggkggggggggggggdggggkggggkkggggk
        .kgkggggggggggggggdgggkggggkkggggk
        ..kgkgggggggggggggggggkggggkkggggk
        ..kgkggggggggggggggdggkggggkkggggk
        ..kgkgggggggggkkkkkkggkggggkkggggk
        ...kgkgggggggkwwwwwwkgkggggkkggggk
        ...kggkgggggkwwwwwwwwkkwwwwkkwwwwk
        ....kkkkkggggkwwwwwwkggkwwkggkwwk.
        .........kkkkkkkkkkkkkkkkkkkkkkk..
        """)

    static let dachshundBodySit2 = Layer(x: 5, y: 14, """
        ........................kkkkk....
        .......................kgggggk...
        ......................kgggggggk..
        ....................kkgggwwwwwgk.
        ..................kkggggwwwwwwwgk
        ....k..........kkkggggggwwwwwwwgk
        ...kgk......kkkgggggggggwwwwwwwgk
        ..kggk..kkkkgggggggggggwwwwwwwwwk
        ..kggkkkgggggggggggggggwwwwwwwwwk
        .kggkkgggggggggggggggggwwwwwwwwwk
        .kggkggggggggggggggggggwwwwwwwwwk
        kggkgggggggggggggggggggwwwwwwwwwk
        kggkgggggggggdddggggggkggkwwkggkk
        .kgkggggggggggggdggggkggggkkggggk
        .kkggggggggggggggdgggkggggkkggggk
        .kgkgggggggggggggggggkggggkkggggk
        .kgkggggggggggggggdggkggggkkggggk
        ..kkgggggggggkkkkkkggkggggkkggggk
        ..kgkgggggggkwwwwwwkgkggggkkggggk
        ..kggkgggggkwwwwwwwwkkwwwwkkwwwwk
        ...kkkkkggggkwwwwwwkggkwwkggkwwk.
        ........kkkkkkkkkkkkkkkkkkkkkkk..
        """)

    static let dachshundBodySleep0 = Layer(x: 1, y: 25, """
        ........kkkkkkkkkkkkkkkkkkkkkkkkkkk.................
        ......kkgggggggggggggggggggggggggggkk...............
        .....kgggggggggggggggggggggggggggggggk..............
        ....kgggggdddddgggggggggggggggggggggggk.............
        .k..kgggddgggggddgggggggggggggggggggggk.............
        kgkkggggdgggggggdggggggggggggggggggggggk............
        kggkkggdgggggggggdggggggggggggggggggggkkkkkkkkkkkk..
        kgggkggdgggggggggdgggggggggggggggggggkwwwwwwwwwwwwk.
        kggggkgdgggggggggdggggggggggggggggggkwwwwwwwwwwwwwwk
        .kggkkkkgggggggggggggggggggggggggggkkkwwwwwwwwwwwwk.
        ..kk....kkkkkkkkkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk..
        """)

    static let dachshundBodySleep1 = Layer(x: 1, y: 24, """
        ..........kkkkkkkkkkkkkkkkkkkkkkk...................
        .......kkkgggggggggggggggggggggggkkk................
        ......kgggggggggggggggggggggggggggggk...............
        .....kgggggggggggggggggggggggggggggggk..............
        ....kgggggdddddgggggggggggggggggggggggk.............
        .k..kgggddgggggddgggggggggggggggggggggk.............
        kgk.kgggdgggggggdgggggggggggggggggggggk.............
        kggkkggdgggggggggdggggggggggggggggggggkkkkkkkkkkkk..
        kggggkgdgggggggggdgggggggggggggggggggkwwwwwwwwwwwwk.
        kgggggkdgggggggggdggggggggggggggggggkwwwwwwwwwwwwwwk
        .kggkkkkkkgggggggggggggggggggggggkkk.kwwwwwwwwwwwwk.
        ..kk......kkkkkkkkkkkkkkkkkkkkkkk.....kkkkkkkkkkkk..
        """)

    static let dachshundBodyHeld0 = Layer(x: 19, y: 15, """
        .........kkkkk.........
        ......kkkwwwwwkkk......
        ..k..kggwwwwwwwggk.....
        .kgkkgggwwwwwwwgggk....
        .kgkkgggwwwwwwwgggkk...
        kgkgkgggwwwwwwwgggkgk..
        kkgggkggwwwwwwwggkgggk.
        kgggggkgwwwwwwwgkgggggk
        kgggggkgwwwwwwwgkgggggk
        kgggggkgwwwwwwwgkgggggk
        kgggggkgwwwwwwwgkgggggk
        kgggggkgwwwwwwwgkgggggk
        .kwwwkkgwwwwwwwgkkwwwk.
        ..kwkkgkwwwwwwwkgkkwk..
        ..kkkgggkwwwwwkgggkk...
        ...kgggggkgggkgggggk...
        ...kgggggkgggkgggggk...
        ...kgggggkkkkkgggggk...
        ....kwwwk.....kwwwk....
        .....kwk.......kwk.....
        ......k.........k......
        """)

    static let dachshundHeads: [String: Layer] = [
        "open": dachshundHeadOpen,
        "closed": dachshundHeadClosed,
        "happy": dachshundHeadHappy,
        "pant": dachshundHeadPant,
    ]

    static let dachshundFrames: [String: [Frame]] = [
        "walk": [
            Frame(body: dachshundBodyWalk0, head: "open", headX: 38, headY: 8, showsNeck: true),
            Frame(body: dachshundBodyWalk1, head: "open", headX: 38, headY: 7, showsNeck: true),
            Frame(body: dachshundBodyWalk2, head: "open", headX: 38, headY: 8, showsNeck: true),
            Frame(body: dachshundBodyWalk3, head: "open", headX: 38, headY: 7, showsNeck: true),
        ],
        "run": [
            Frame(body: dachshundBodyWalk0, head: "pant", headX: 38, headY: 8, showsNeck: true),
            Frame(body: dachshundBodyWalk1, head: "pant", headX: 38, headY: 7, showsNeck: true),
            Frame(body: dachshundBodyWalk2, head: "pant", headX: 38, headY: 8, showsNeck: true),
            Frame(body: dachshundBodyWalk3, head: "pant", headX: 38, headY: 7, showsNeck: true),
        ],
        "sit": [
            Frame(body: dachshundBodySit0, head: "open", headX: 32, headY: 5, showsNeck: true),
            Frame(body: dachshundBodySit1, head: "open", headX: 32, headY: 5, showsNeck: true),
            Frame(body: dachshundBodySit2, head: "open", headX: 32, headY: 5, showsNeck: true),
            Frame(body: dachshundBodySit1, head: "open", headX: 32, headY: 5, showsNeck: true),
        ],
        "pant": [
            Frame(body: dachshundBodySit0, head: "pant", headX: 32, headY: 5, showsNeck: true),
            Frame(body: dachshundBodySit1, head: "pant", headX: 32, headY: 5, showsNeck: true),
            Frame(body: dachshundBodySit2, head: "pant", headX: 32, headY: 5, showsNeck: true),
            Frame(body: dachshundBodySit1, head: "pant", headX: 32, headY: 5, showsNeck: true),
        ],
        "blink": [
            Frame(body: dachshundBodySit1, head: "closed", headX: 32, headY: 5, showsNeck: true),
        ],
        "happy": [
            Frame(body: dachshundBodySit0, head: "happy", headX: 32, headY: 5, showsNeck: true),
            Frame(body: dachshundBodySit1, head: "happy", headX: 32, headY: 5, showsNeck: true),
            Frame(body: dachshundBodySit2, head: "happy", headX: 32, headY: 5, showsNeck: true),
            Frame(body: dachshundBodySit1, head: "happy", headX: 32, headY: 5, showsNeck: true),
        ],
        "sleep": [
            Frame(body: dachshundBodySleep0, head: "closed", headX: 35, headY: 18, showsNeck: false),
            Frame(body: dachshundBodySleep1, head: "closed", headX: 35, headY: 18, showsNeck: false),
        ],
        "held": [
            Frame(body: dachshundBodyHeld0, head: "open", headX: 29, headY: 7, showsNeck: true),
        ],
    ]

    static let dachshundPalette: Palette = [
        "k": 0x3B1A14,
        "g": 0x934A2B,
        "w": 0xDD9557,
        "d": 0x6B2F1E,
        "b": 0x24120F,
        "i": 0x24120F,
        "u": 0x24120F,
        "h": 0xFFFFFF,
        "p": 0xFF8C9A,
        "o": 0xE56B7D,
        "c": 0x3FA7A0,
        "y": 0xFFD45A,
        "v": 0x8DA046,
        "V": 0x687A2C,
        "r": 0xE2383F,
        "R": 0xFFE3DA,
    ]

    static let creamHeadOpen = Layer(x: -9, y: 0, """
        ......kkkkkkkk...........
        ....kkggggggggkk.........
        ...kggggggggggggk........
        ..kggggggggggiigggk......
        ..kdkkkkggggihhigk.......
        .kdddeddkgggihuigggkk....
        .kdeddddkgggiuuiggggkkk..
        .kdedddedkgggiigggggggkbk
        kddedddedkgggggwwwwwwwbbk
        kdeddedddkggwwwwwwwwwwwk.
        kdeddeddekgwwwwwwbbbbbk..
        kddedddedkggwwwwwwwwwk...
        kdedddeddkkkwwwwkkkkk....
        kdeddeddek..kkkk.........
        kdedkeddk................
        .kedkdek.................
        .kkdkkk..................
        ...k.....................
        """)

    static let creamHeadClosed = Layer(x: -9, y: 0, """
        ......kkkkkkkk...........
        ....kkggggggggkk.........
        ...kggggggggggggk........
        ..kgggggggggggggggk......
        ..kdkkkkgggggggggk.......
        .kdddeddkggggggggggkk....
        .kdeddddkgggiggiggggkkk..
        .kdedddedkgggiigggggggkbk
        kddedddedkgggggwwwwwwwbbk
        kdeddedddkggwwwwwwwwwwwk.
        kdeddeddekgwwwwwwbbbbbk..
        kddedddedkggwwwwwwwwwk...
        kdedddeddkkkwwwwkkkkk....
        kdeddeddek..kkkk.........
        kdedkeddk................
        .kedkdek.................
        .kkdkkk..................
        ...k.....................
        """)

    static let creamHeadHappy = Layer(x: -9, y: 0, """
        ......kkkkkkkk...........
        ....kkggggggggkk.........
        ...kggggggggggggk........
        ..kgggggggggggggggk......
        ..kdkkkkgggggggggk.......
        .kdddeddkggggiiggggkk....
        .kdeddddkgggiggiggggkkk..
        .kdedddedkggggggggggggkbk
        kddedddedkgggggwwwwwwwbbk
        kdeddedddkggwwwwwwwwwwwk.
        kdeddeddekgwwwwwwbbbbbk..
        kddedddedkggwwkppkwwwk...
        kdedddeddkkkwwkpokkkk....
        kdeddeddek..kkkppk.......
        kdedkeddk......kk........
        .kedkdek.................
        .kkdkkk..................
        ...k.....................
        """)

    static let creamHeadPant = Layer(x: -9, y: 0, """
        ......kkkkkkkk...........
        ....kkggggggggkk.........
        ...kggggggggggggk........
        ..kggggggggggiigggk......
        ..kdkkkkggggihhigk.......
        .kdddeddkgggihuigggkk....
        .kdeddddkgggiuuiggggkkk..
        .kdedddedkgggiigggggggkbk
        kddedddedkgggggwwwwwwwbbk
        kdeddedddkggwwwwwwwwwwwk.
        kdeddeddekgwwwwwwbbbbbk..
        kddedddedkggwwkppkwwwk...
        kdedddeddkkkwwkpokkkk....
        kdeddeddek..kkkppk.......
        kdedkeddk......kk........
        .kedkdek.................
        .kkdkkk..................
        ...k.....................
        """)

    static let creamCollar = Layer(x: -6, y: 11, """
        .kkkkkkkkkkkkk.
        kccccccccccccck
        kcccccckkccccck
        .kkkkkkyykkkkk.
        ......kyyk.....
        .......kk......
        """)

    static let creamBandana = Layer(x: -6, y: 11, """
        .kkkkkkkkkkkkk.
        krrrrrrrrrrrrrk
        krrrRrrrrRrrrrk
        .krrrrrrrrrrrk.
        ..krrrrRrrRrk..
        ...krRrrrrrk...
        ....krrrrrk....
        .....krrrk.....
        ......krk......
        .......k.......
        """)

    static let creamRibbon = Layer(x: -3, y: 12, """
        .kkk.kkk.
        kvvvkvvvk
        kvVvvvVvk
        .kkvvvkk.
        .kvvkvvk.
        .kvVkVvk.
        kvvk.kvvk
        .kk...kk.
        """)

    static let creamStraps = Layer(x: -1, y: 0, """
        .kk.
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        kVvk
        .kk.
        """)

    static let creamBodyWalk0 = Layer(x: -1, y: 8, """
        ...k...........................................
        ..kgk..........................................
        .kgggk.........................................
        .kgggk.........................................
        .kgggk.........................................
        .kwggk.........................................
        kwwgggk........................................
        kwwgggk...............................k........
        kwwgggk.............................kkgkk......
        .kwggggk...........................kgggggk.....
        .kwggggk.kkkkkkkkkkkkkkkkkkkkkkkkkkgggggggk....
        ..kgggkkkgggggggggggggggggggggggggkgggggggwk...
        ...kgkgggggggggggggggggggggggggggkggggggggwwk..
        ...kkgggggggggggggggggggggggggggggkgggggggwwkk.
        ....kggggggggggggggggggggggggggggggkkkkkkkkkgk.
        ....kgggggggggggggggggggggggggggggggggggggggkwk
        ...kgggggggggggggggggggggggggggggggggggggwwwwkk
        ....kggggggggggggggggggggggggggggggggggggwwwkwk
        ....kggggggggggggggggggggggggggggggggggggwwwwk.
        ....kkggggkggwwggwwggwwggwwggwwggwwggwwkggggkkk
        .....kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggkdk
        .....kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggkdk
        .....kggggkkkwwkkwwkkwwkkwwkkwwkkwwkkwwkggggkdk
        .....kggggkddkk..kk..kk..kk..kk..kk..kkkggggkdk
        .....kggggkwwwk........................kggggkwk
        .....kwwwwkwwk.........................kwwwwkk.
        ......kwwk.kk...........................kwwkk..
        .......kk................................kk....
        """)

    static let creamBodyWalk1 = Layer(x: 0, y: 7, """
        .....k........................................
        ....kgk.......................................
        ...kgggk......................................
        ..kgggk.......................................
        ..kgggk.......................................
        .kwgggk.......................................
        kwwgggk.......................................
        kwwgggk.......................................
        kwwgggk..............................k........
        .kwgggk............................kkgkk......
        .kwgggk.kkkkkkkkkkkkkkkkkkkkkkkkkkkgggggk.....
        .kwggkkkgggggggggggggggggggggggggkgggggggkk...
        ..kgkggggggggggggggggggggggggggggkgggggggwkk..
        ..kkggggggggggggggggggggggggggggkggggggggwwkk.
        ...kgggggggggggggggggggggggggggggkkkkkkkkkkgk.
        ...kgggggggggggggggggggggggggggggggggggggggkwk
        ..kgggggggggggggggggggggggggggggggggggggwwwwkk
        ...kggggggggggggggggggggggggggggggggggggwwwkwk
        ...kggggggggggggggggggggggggggggggggggggwwwwk.
        ..kggggkwwggwwggwwggwwggwwggwwggwwggwwggkggggk
        ..kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggk
        ..kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggk
        ..kggggkwwkkwwkkwwkkwwkkwwkkwwkkwwkkwwkkkggggk
        ..kggggkkkkdkkdkkk..kk..kk..kk..kk..kkkdkggggk
        ..kggggk..kddddk......................kdkggggk
        ..kggggk..kddddk......................kdkggggk
        ..kwwwwk..kwwwwk......................kwkwwwwk
        ...kwwk....kwwk........................kwkwwk.
        ....kk......kk..........................kkkk..
        """)

    static let creamBodyWalk2 = Layer(x: -1, y: 8, """
        ...k...........................................
        ..kgk..........................................
        .kgggk.........................................
        .kgggk.........................................
        .kgggk.........................................
        .kwggk.........................................
        kwwgggk........................................
        kwwgggk...............................k........
        kwwgggk.............................kkgkk......
        .kwggggk...........................kgggggk.....
        .kwggggk.kkkkkkkkkkkkkkkkkkkkkkkkkkgggggggk....
        ..kgggkkkgggggggggggggggggggggggggkgggggggwk...
        ...kgkgggggggggggggggggggggggggggkggggggggwwk..
        ...kkgggggggggggggggggggggggggggggkgggggggwwkk.
        ....kggggggggggggggggggggggggggggggkkkkkkkkkgk.
        ....kgggggggggggggggggggggggggggggggggggggggkwk
        ...kgggggggggggggggggggggggggggggggggggggwwwwkk
        ....kggggggggggggggggggggggggggggggggggggwwwkwk
        ....kggggggggggggggggggggggggggggggggggggwwwwk.
        ....kkggggkggwwggwwggwwggwwggwwggwwggwwkggggkkk
        .....kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggkdk
        .....kggggkwwwwwwwwwwwwwwwwwwwwwwwwwwwwkggggkdk
        .....kggggkkkwwkkwwkkwwkkwwkkwwkkwwkkwwkggggkdk
        .....kggggkddkk..kk..kk..kk..kk..kk..kkkggggkdk
        .....kwwwwkdddk........................kwwwwkdk
        ......kwwkwwwwk.........................kwwkwwk
        .......kk.kwwk...........................kkwwk.
        ...........kk..............................kk..
        """)

    static let creamBodyWalk3 = Layer(x: -3, y: 8, """
        ..k................................................
        .kgk...............................................
        kgggk..............................................
        .kgggk.............................................
        .kgggk.............................................
        .kwwggk............................................
        .kwwgggk...........................................
        .kwwgggk................................k..........
        .kwwggggk.............................kkgkk........
        ..kwggggk..kkkkkkkkkkkkkkkkkkkkkkkkkkkgggggk.......
        ...kggggkkkgggggggggggggggggggggggggkgggggggkk.....
        ....kggkggggggggggggggggggggggggggggkgggggggwkk....
        .....kkggggggggggggggggggggggggggggkggggggggwwkk...
        .....kkgggggggggggggggggggggggggggggkkkkkkkkkkgk...
        ......kgggggggggggggggggggggggggggggggggggggggkwk..
        .....kgggggggggggggggggggggggggggggggggggggwwwwkk..
        ......kggggggggggggggggggggggggggggggggggggwwwkwk..
        ......kggggggggggggggggggggggggggggggggggggwwwwkdk.
        ......kggkggggkwwggwwggwwggwwggwwggwwggkggggkwwkddk
        .......kgkggggkwwwwwwwwwwwwwwwwwwwwwwwwkggggkwkdddk
        ........kkggggkwwwwwwwwwwwwwwwwwwwwwwwwkggggkkddddk
        .........kggggkwwkkwwkkwwkkwwkkwwkkwwkkkggggkkddddk
        .........kggggkkk..kk..kk..kk..kk..kk..kggggkkddddk
        .........kggggk........................kggggkkddddk
        .........kggggk........................kggggkkddddk
        .........kwwwwk........................kwwwwkkwwwwk
        ..........kwwk..........................kwwk..kwwk.
        ...........kk............................kk....kk..
        """)

    static let creamBodySit0 = Layer(x: 1, y: 14, """
        ............................kkkkk....
        ...........................kgggggk...
        ..........................kgggggggk..
        ........................kkgggwwwewgk.
        ......................kkggggwwwwwwwgk
        ..k................kkkggggggwwwewwwgk
        .kgk............kkkgggggggggewwwwewgk
        kgggk.......kkkkgggggggggggwwwwwwwwwk
        .kgggk....kkgggggggggggggggewwwwewwwk
        .kgggk...kgggggggggggggggggwwewwwwewk
        .kwwggk.kggggggggggggggggggwwwwwwwwwk
        .kwwgggkgggggggggggggggggggwewwwwewwk
        .kwwgggkgggggggggdddggggggkggkewkggkk
        .kwwgggkggggggggggggdggggkggggkkggggk
        ..kwggkggggggggggggggdgggkggggkkggggk
        ...kgggkgggggggggggggggggkggggkkggggk
        ....kggkggggggggggggggdggkggggkkggggk
        .....kgkgggggggggkkkkkkggkggggkkggggk
        .....kggkgggggggkwwwwwwkgkggggkkggggk
        ......kggkgggggkwwwwwwwwkkwwwwkkwwwwk
        .......kkkkkggggkwwwwwwkggkwwkggkwwk.
        ............kkkkkkkkkkkkkkkkkkkkkkk..
        """)

    static let creamBodySit1 = Layer(x: 3, y: 14, """
        ..........................kkkkk....
        .........................kgggggk...
        ........................kgggggggk..
        ......................kkgggwwwewgk.
        ...k................kkggggwwwwwwwgk
        ..kgk............kkkggggggwwwewwwgk
        .kgggk........kkkgggggggggewwwwewgk
        .kgggk....kkkkgggggggggggwwwwwwwwwk
        .kgggk..kkgggggggggggggggewwwwewwwk
        .kwggk.kgggggggggggggggggwwewwwwewk
        kwwgggkggggggggggggggggggwwwwwwwwwk
        kwwggkgggggggggggggggggggwewwwwewwk
        kwwggkgggggggggdddggggggkggkewkggkk
        .kwggkggggggggggggdggggkggggkkggggk
        .kwgkggggggggggggggdgggkggggkkggggk
        ..kggkgggggggggggggggggkggggkkggggk
        ...kgkggggggggggggggdggkggggkkggggk
        ...kgkgggggggggkkkkkkggkggggkkggggk
        ....kgkgggggggkwwwwwwkgkggggkkggggk
        ....kggkgggggkwwwwwwwwkkwwwwkkwwwwk
        .....kkkkkggggkwwwwwwkggkwwkggkwwk.
        ..........kkkkkkkkkkkkkkkkkkkkkkk..
        """)

    static let creamBodySit2 = Layer(x: 4, y: 14, """
        .........................kkkkk....
        ........................kgggggk...
        .......................kgggggggk..
        .....................kkgggwwwewgk.
        .....k.............kkggggwwwwwwwgk
        ....kgk.........kkkggggggwwwewwwgk
        ...kgggk.....kkkgggggggggewwwwewgk
        ..kgggk..kkkkgggggggggggwwwwwwwwwk
        ..kgggkkkgggggggggggggggewwwwewwwk
        .kwgggkgggggggggggggggggwwewwwwewk
        kwwggkggggggggggggggggggwwwwwwwwwk
        kwwgkgggggggggggggggggggwewwwwewwk
        kwwgkgggggggggdddggggggkggkewkggkk
        .kwgkggggggggggggdggggkggggkkggggk
        .kwkggggggggggggggdgggkggggkkggggk
        .kwgkgggggggggggggggggkggggkkggggk
        ..kgkggggggggggggggdggkggggkkggggk
        ..kgkgggggggggkkkkkkggkggggkkggggk
        ...kgkgggggggkwwwwwwkgkggggkkggggk
        ...kggkgggggkwwwwwwwwkkwwwwkkwwwwk
        ....kkkkkggggkwwwwwwkggkwwkggkwwk.
        .........kkkkkkkkkkkkkkkkkkkkkkk..
        """)

    static let creamBodySleep0 = Layer(x: 1, y: 25, """
        ........kkkkkkkkkkkkkkkkkkkkkkkkkkk.................
        ......kkgggggggggggggggggggggggggggkk...............
        .....kgggggggggggggggggggggggggggggggk..............
        ....kgggggdddddgggggggggggggggggggggggk.............
        .k..kgggddgggggddgggggggggggggggggggggk.............
        kgkkggggdgggggggdggggggggggggggggggggggk............
        kggkkggdgggggggggdggggggggggggggggggggkkkkkkkkkkkk..
        kgggkggdgggggggggdgggggggggggggggggggkwwwwwwwwwwwwk.
        kggggkgdgggggggggdggggggggggggggggggkwwwwwwwwwwwwwwk
        .kggkkkkgggggggggggggggggggggggggggkkkwwwwwwwwwwwwk.
        ..kk....kkkkkkkkkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk..
        """)

    static let creamBodySleep1 = Layer(x: 1, y: 24, """
        ..........kkkkkkkkkkkkkkkkkkkkkkk...................
        .......kkkgggggggggggggggggggggggkkk................
        ......kgggggggggggggggggggggggggggggk...............
        .....kgggggggggggggggggggggggggggggggk..............
        ....kgggggdddddgggggggggggggggggggggggk.............
        .k..kgggddgggggddgggggggggggggggggggggk.............
        kgk.kgggdgggggggdgggggggggggggggggggggk.............
        kggkkggdgggggggggdggggggggggggggggggggkkkkkkkkkkkk..
        kggggkgdgggggggggdgggggggggggggggggggkwwwwwwwwwwwwk.
        kgggggkdgggggggggdggggggggggggggggggkwwwwwwwwwwwwwwk
        .kggkkkkkkgggggggggggggggggggggggkkk.kwwwwwwwwwwwwk.
        ..kk......kkkkkkkkkkkkkkkkkkkkkkk.....kkkkkkkkkkkk..
        """)

    static let creamBodyHeld0 = Layer(x: 18, y: 15, """
        ..........kkkkk.........
        ...k...kkkwwwwwkkk......
        ..kgk.kggwwwwwwwggk.....
        .kgggkgggwwwwwwwgggk....
        .kggkkgggwwwwwwwgggkk...
        .kgkgkgggwwwwwwwgggkgk..
        .kkgggkggwwwwwwwggkgggk.
        kkgggggkgwwwwwwwgkgggggk
        kkgggggkgwwwwwwwgkgggggk
        kkgggggkgwwwwwwwgkgggggk
        .kgggggkgwwwwwwwgkgggggk
        .kgggggkgwwwwwwwgkgggggk
        ..kwwwkkgwwwwwwwgkkwwwk.
        ...kwkkgkwwwwwwwkgkkwk..
        ...kkkgggkwwwwwkgggkk...
        ....kgggggkgggkgggggk...
        ....kgggggkgggkgggggk...
        ....kgggggkkkkkgggggk...
        .....kwwwk.....kwwwk....
        ......kwk.......kwk.....
        .......k.........k......
        """)

    static let creamHeads: [String: Layer] = [
        "open": creamHeadOpen,
        "closed": creamHeadClosed,
        "happy": creamHeadHappy,
        "pant": creamHeadPant,
    ]

    static let creamFrames: [String: [Frame]] = [
        "walk": [
            Frame(body: creamBodyWalk0, head: "open", headX: 38, headY: 8, showsNeck: true),
            Frame(body: creamBodyWalk1, head: "open", headX: 38, headY: 7, showsNeck: true),
            Frame(body: creamBodyWalk2, head: "open", headX: 38, headY: 8, showsNeck: true),
            Frame(body: creamBodyWalk3, head: "open", headX: 38, headY: 7, showsNeck: true),
        ],
        "run": [
            Frame(body: creamBodyWalk0, head: "pant", headX: 38, headY: 8, showsNeck: true),
            Frame(body: creamBodyWalk1, head: "pant", headX: 38, headY: 7, showsNeck: true),
            Frame(body: creamBodyWalk2, head: "pant", headX: 38, headY: 8, showsNeck: true),
            Frame(body: creamBodyWalk3, head: "pant", headX: 38, headY: 7, showsNeck: true),
        ],
        "sit": [
            Frame(body: creamBodySit0, head: "open", headX: 32, headY: 5, showsNeck: true),
            Frame(body: creamBodySit1, head: "open", headX: 32, headY: 5, showsNeck: true),
            Frame(body: creamBodySit2, head: "open", headX: 32, headY: 5, showsNeck: true),
            Frame(body: creamBodySit1, head: "open", headX: 32, headY: 5, showsNeck: true),
        ],
        "pant": [
            Frame(body: creamBodySit0, head: "pant", headX: 32, headY: 5, showsNeck: true),
            Frame(body: creamBodySit1, head: "pant", headX: 32, headY: 5, showsNeck: true),
            Frame(body: creamBodySit2, head: "pant", headX: 32, headY: 5, showsNeck: true),
            Frame(body: creamBodySit1, head: "pant", headX: 32, headY: 5, showsNeck: true),
        ],
        "blink": [
            Frame(body: creamBodySit1, head: "closed", headX: 32, headY: 5, showsNeck: true),
        ],
        "happy": [
            Frame(body: creamBodySit0, head: "happy", headX: 32, headY: 5, showsNeck: true),
            Frame(body: creamBodySit1, head: "happy", headX: 32, headY: 5, showsNeck: true),
            Frame(body: creamBodySit2, head: "happy", headX: 32, headY: 5, showsNeck: true),
            Frame(body: creamBodySit1, head: "happy", headX: 32, headY: 5, showsNeck: true),
        ],
        "sleep": [
            Frame(body: creamBodySleep0, head: "closed", headX: 35, headY: 18, showsNeck: false),
            Frame(body: creamBodySleep1, head: "closed", headX: 35, headY: 18, showsNeck: false),
        ],
        "held": [
            Frame(body: creamBodyHeld0, head: "open", headX: 29, headY: 7, showsNeck: true),
        ],
    ]

    static let creamPalette: Palette = [
        "k": 0x8A5A38,
        "g": 0xEDC58F,
        "w": 0xFFF0D8,
        "d": 0xF3D5A6,
        "e": 0xD9A96C,
        "b": 0x3A2420,
        "i": 0x1E1614,
        "u": 0x1E1614,
        "h": 0xFFFFFF,
        "p": 0xFF9AA5,
        "o": 0xE8707F,
        "c": 0xE8798F,
        "y": 0xFFD45A,
        "v": 0x8DA046,
        "V": 0x687A2C,
        "r": 0xE2383F,
        "R": 0xFFE3DA,
    ]

    static let huskyHeadOpen = Layer(x: -11, y: 0, """
        ...k...............k...
        ..kgk.............kgk..
        ..kggk...........kggk..
        .kggpgk.........kgpggk.
        .kgppgk.........kgppgk.
        .kgpppgkkkkkkkkkgpppgk.
        .kgppgggggggggggggppgk.
        .kgggggggggggggggggggk.
        .kggggggwgggggwggggggk.
        kgggwwwwwgggggwwwwwgggk
        kggwwiiwwwgggwwwiiwwggk
        kggwihhiwwgggwwihhiwggk
        kgwwihuiwwgggwwihuiwwgk
        kwwwiuuiwwwgwwwiuuiwwwk
        kwwwwiiwwwbbbwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwwbwwwwwwwwwk.
        .kkwwwwwbwwbwwbwwwwwkk.
        ..kwwwwwwbbwbbwwwwwwk..
        ...kkwwwwwwwwwwwwwkk...
        .....kkkkkkkkkkkkk.....
        """)

    static let huskyHeadClosed = Layer(x: -11, y: 0, """
        ...k...............k...
        ..kgk.............kgk..
        ..kggk...........kggk..
        .kggpgk.........kgpggk.
        .kgppgk.........kgppgk.
        .kgpppgkkkkkkkkkgpppgk.
        .kgppgggggggggggggppgk.
        .kgggggggggggggggggggk.
        .kggggggwgggggwggggggk.
        kgggwwwwwgggggwwwwwgggk
        kggwwwwwwwgggwwwwwwwggk
        kggwwwwwwwgggwwwwwwwggk
        kgwwwwwwwwgggwwwwwwwwgk
        kwwwiwwiwwwgwwwiwwiwwwk
        kwwwwiiwwwbbbwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwwbwwwwwwwwwk.
        .kkwwwwwbwwbwwbwwwwwkk.
        ..kwwwwwwbbwbbwwwwwwk..
        ...kkwwwwwwwwwwwwwkk...
        .....kkkkkkkkkkkkk.....
        """)

    static let huskyHeadHappy = Layer(x: -11, y: 0, """
        ...k...............k...
        ..kgk.............kgk..
        ..kggk...........kggk..
        .kggpgk.........kgpggk.
        .kgppgk.........kgppgk.
        .kgpppgkkkkkkkkkgpppgk.
        .kgppgggggggggggggppgk.
        .kgggggggggggggggggggk.
        .kggggggwgggggwggggggk.
        kgggwwwwwgggggwwwwwgggk
        kggwwwwwwwgggwwwwwwwggk
        kggwwwwwwwgggwwwwwwwggk
        kgwwwiiwwwgggwwwiiwwwgk
        kwwwiwwiwwwgwwwiwwiwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwwbwwwwwwwwwk.
        .kkwwwwwbwwbwwbwwwwwkk.
        ..kwwwwwwkpppkwwwwwwk..
        ...kkwwwwkpopkwwwwkk...
        .....kkkkkpopkkkkk.....
        .........kpppk.........
        ..........kkk..........
        """)

    static let huskyHeadPant = Layer(x: -11, y: 0, """
        ...k...............k...
        ..kgk.............kgk..
        ..kggk...........kggk..
        .kggpgk.........kgpggk.
        .kgppgk.........kgppgk.
        .kgpppgkkkkkkkkkgpppgk.
        .kgppgggggggggggggppgk.
        .kgggggggggggggggggggk.
        .kggggggwgggggwggggggk.
        kgggwwwwwgggggwwwwwgggk
        kggwwiiwwwgggwwwiiwwggk
        kggwihhiwwgggwwihhiwggk
        kgwwihuiwwgggwwihuiwwgk
        kwwwiuuiwwwgwwwiuuiwwwk
        kwwwwiiwwwbbbwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwwbwwwwwwwwwk.
        .kkwwwwwbwwbwwbwwwwwkk.
        ..kwwwwwwkpppkwwwwwwk..
        ...kkwwwwkpopkwwwwkk...
        .....kkkkkpopkkkkk.....
        .........kpppk.........
        ..........kkk..........
        """)

    static let huskyHeadOpenHat = Layer(x: -11, y: 5, """
        ......kkkkkkkkkkk......
        ....kkgggggggggggkk....
        ..kkgggggggggggggggkk..
        .kggggggwgggggwggggggk.
        kgggwwwwwgggggwwwwwgggk
        kggwwiiwwwgggwwwiiwwggk
        kggwihhiwwgggwwihhiwggk
        kgwwihuiwwgggwwihuiwwgk
        kwwwiuuiwwwgwwwiuuiwwwk
        kwwwwiiwwwbbbwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwwbwwwwwwwwwk.
        .kkwwwwwbwwbwwbwwwwwkk.
        ..kwwwwwwbbwbbwwwwwwk..
        ...kkwwwwwwwwwwwwwkk...
        .....kkkkkkkkkkkkk.....
        """)

    static let huskyHeadClosedHat = Layer(x: -11, y: 5, """
        ......kkkkkkkkkkk......
        ....kkgggggggggggkk....
        ..kkgggggggggggggggkk..
        .kggggggwgggggwggggggk.
        kgggwwwwwgggggwwwwwgggk
        kggwwwwwwwgggwwwwwwwggk
        kggwwwwwwwgggwwwwwwwggk
        kgwwwwwwwwgggwwwwwwwwgk
        kwwwiwwiwwwgwwwiwwiwwwk
        kwwwwiiwwwbbbwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwwbwwwwwwwwwk.
        .kkwwwwwbwwbwwbwwwwwkk.
        ..kwwwwwwbbwbbwwwwwwk..
        ...kkwwwwwwwwwwwwwkk...
        .....kkkkkkkkkkkkk.....
        """)

    static let huskyHeadHappyHat = Layer(x: -11, y: 5, """
        ......kkkkkkkkkkk......
        ....kkgggggggggggkk....
        ..kkgggggggggggggggkk..
        .kggggggwgggggwggggggk.
        kgggwwwwwgggggwwwwwgggk
        kggwwwwwwwgggwwwwwwwggk
        kggwwwwwwwgggwwwwwwwggk
        kgwwwiiwwwgggwwwiiwwwgk
        kwwwiwwiwwwgwwwiwwiwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwwbwwwwwwwwwk.
        .kkwwwwwbwwbwwbwwwwwkk.
        ..kwwwwwwkpppkwwwwwwk..
        ...kkwwwwkpopkwwwwkk...
        .....kkkkkpopkkkkk.....
        .........kpppk.........
        ..........kkk..........
        """)

    static let huskyHeadPantHat = Layer(x: -11, y: 5, """
        ......kkkkkkkkkkk......
        ....kkgggggggggggkk....
        ..kkgggggggggggggggkk..
        .kggggggwgggggwggggggk.
        kgggwwwwwgggggwwwwwgggk
        kggwwiiwwwgggwwwiiwwggk
        kggwihhiwwgggwwihhiwggk
        kgwwihuiwwgggwwihuiwwgk
        kwwwiuuiwwwgwwwiuuiwwwk
        kwwwwiiwwwbbbwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwwbwwwwwwwwwk.
        .kkwwwwwbwwbwwbwwwwwkk.
        ..kwwwwwwkpppkwwwwwwk..
        ...kkwwwwkpopkwwwwkk...
        .....kkkkkpopkkkkk.....
        .........kpppk.........
        ..........kkk..........
        """)

    static let huskyCollar = Layer(x: -8, y: 19, """
        .kkkkkkkkkkkkkkk.
        kccccccccccccccck
        kccccccckkcccccck
        .kkkkkkkyykkkkkk.
        .......kyyk......
        ........kk.......
        """)

    static let huskyBandana = Layer(x: -8, y: 19, """
        .kkkkkkkkkkkkkkk.
        krrrrrrrrrrrrrrrk
        krrrrRrrrrRrrrrrk
        .krrrrrrrrrrrrrk.
        ..krrrrrRrrRrrk..
        ...krrRrrrrrrk...
        ....krrrrrrrk....
        .....krrrrrk.....
        ......krrrk......
        .......kkk.......
        """)

    static let huskyRibbon = Layer(x: -4, y: 20, """
        .kkk.kkk.
        kvvvkvvvk
        kvVvvvVvk
        .kkvvvkk.
        .kvvkvvk.
        .kvVkVvk.
        kvvk.kvvk
        .kk...kk.
        """)

    static let huskyStraps = Layer(x: -11, y: 9, """
        kvV.................Vvk
        kvV.................Vvk
        kvV.................Vvk
        kvV.................Vvk
        kvV.................Vvk
        kvV.................Vvk
        kvV.................Vvk
        .kvV...............Vvk.
        .kvV...............Vvk.
        ..kvV.............Vvk..
        ...kvV...........Vvk...
        """)

    static let huskyBodyWalk0 = Layer(x: 6, y: 4, """
        ....kkkkkkk.........................
        ..kkwwwwwwwk........................
        .kwwwwwwwwwk........................
        .kwwwwwwwwwk........................
        kwwwwwwwwwk.........................
        kwwwwwwwkk..........................
        kgggggggk...........................
        kgggggggk...........................
        kgggggggk...........................
        kgggggggk...........................
        kgggggggk...........................
        .kggggggk..kkkkkkkkkkkkkkkkkkk......
        .kggggggkkkqqqqqqqqqqqqqqqggggkkk...
        ..kggggkqqqqqqqqqqqqqqqqqqgggggggk..
        ...kggkqqqqqqqqqqqqqqqqqqqggggggggk.
        ....kgkqggqqqggqqqggqqqggqggggggggk.
        .....kkgggggggggggggggggggggggggggk.
        .....kgggggggggggggggggggggggggggggk
        .....kgggggggggggggggggggggggwwwwwwk
        .....kgggggggggggggggggggggggwwwwwwk
        ......kggggggggggggggggggggggwwwwwk.
        ......kgwwwwwwggwwggwwggwwggwwwwwwk.
        ......kkwwwwkwwwwwwwwwwwwwwwkwwwwkkk
        .......kwwwwkwwwwwwwwwwwwwwwkwwwwkek
        .......kwwwwkwwwwwwwwwwwwwwwkwwwwkek
        .......kwwwwkkkkkkkkkkkkkkkkkwwwwkek
        .......kwwwwkeeek...........kwwwwkek
        .......kwwwwkeeek...........kwwwwkek
        .......kwwwwkeeek...........kwwwwkek
        .......kwwwwkeek............kwwwwkk.
        ........kwwk.kk..............kwwkk..
        .........kk...................kk....
        """)

    static let huskyBodyWalk1 = Layer(x: 7, y: 3, """
        .....kk............................
        ...kkwwkkkkk.......................
        ..kwwwwwwwwwk......................
        ..kwwwwwwwwwk......................
        .kwwwwwwwwwwk......................
        .kwwwwwwwwkk.......................
        .kggggggkk.........................
        .kggggggk..........................
        .kggggggk..........................
        .kggggggk..........................
        kgggggggk..........................
        .kggggggk.kkkkkkkkkkkkkkkkkkk......
        .kgggggkkkqqqqqqqqqqqqqqqggggkkk...
        ..kgggkqqqqqqqqqqqqqqqqqqgggggggk..
        ..kggkqqqqqqqqqqqqqqqqqqqggggggggk.
        ...kgkqggqqqggqqqggqqqggqggggggggk.
        ....kkgggggggggggggggggggggggggggk.
        ....kgggggggggggggggggggggggggggggk
        ....kgggggggggggggggggggggggwwwwwwk
        ....kgggggggggggggggggggggggwwwwwwk
        .....kggggggggggggggggggggggwwwwwk.
        .....kwwwggwwggwwggwwggwwggwwwwwwk.
        ....kwwwwkwwwwwwwwwwwwwwwwwwwkwwwwk
        ....kwwwwkwwwwwwwwwwwwwwwwwwwkwwwwk
        ....kwwwwkwwwwwwwwwwwwwwwwwwwkwwwwk
        ....kwwwwkkkkkkkkkkkkkkkkkkkkkwwwwk
        ....kwwwwk..keeeek.........kekwwwwk
        ....kwwwwk..keeeek.........kekwwwwk
        ....kwwwwk..keeeek.........kekwwwwk
        ....kwwwwk..keeeek.........kekwwwwk
        ....kwwwwk..keeeek.........kekwwwwk
        .....kwwk....keek...........kekwwk.
        ......kk......kk.............kkkk..
        """)

    static let huskyBodyWalk2 = Layer(x: 6, y: 4, """
        ....kkkkkkk.........................
        ..kkwwwwwwwk........................
        .kwwwwwwwwwk........................
        .kwwwwwwwwwk........................
        kwwwwwwwwwk.........................
        kwwwwwwwkk..........................
        kgggggggk...........................
        kgggggggk...........................
        kgggggggk...........................
        kgggggggk...........................
        kgggggggk...........................
        .kggggggk..kkkkkkkkkkkkkkkkkkk......
        .kggggggkkkqqqqqqqqqqqqqqqggggkkk...
        ..kggggkqqqqqqqqqqqqqqqqqqgggggggk..
        ...kggkqqqqqqqqqqqqqqqqqqqggggggggk.
        ....kgkqggqqqggqqqggqqqggqggggggggk.
        .....kkgggggggggggggggggggggggggggk.
        .....kgggggggggggggggggggggggggggggk
        .....kgggggggggggggggggggggggwwwwwwk
        .....kgggggggggggggggggggggggwwwwwwk
        ......kggggggggggggggggggggggwwwwwk.
        ......kgwwwwwwggwwggwwggwwggwwwwwwk.
        ......kkwwwwkwwwwwwwwwwwwwwwkwwwwkkk
        .......kwwwwkwwwwwwwwwwwwwwwkwwwwkek
        .......kwwwwkwwwwwwwwwwwwwwwkwwwwkek
        .......kwwwwkkkkkkkkkkkkkkkkkwwwwkek
        .......kwwwwkeeek...........kwwwwkek
        .......kwwwwkeeek...........kwwwwkek
        .......kwwwwkeeek...........kwwwwkek
        ........kwwkeeeek............kwwkeek
        .........kk.keek..............kkeek.
        .............kk.................kk..
        """)

    static let huskyBodyWalk3 = Layer(x: 4, y: 3, """
        .......kkk..............................
        ....kkkwwwk.............................
        ..kkwwwwwwk.............................
        .kwwwwwwwwk.............................
        .kwwwwwwwk..............................
        kwwwwwwwk...............................
        .kggggggk...............................
        .kggggggk...............................
        .kggggggk...............................
        .kggggggk...............................
        .kgggggggk..............................
        .kgggggggk...kkkkkkkkkkkkkkkkkkk........
        ..kgggggggkkkqqqqqqqqqqqqqqqggggkkk.....
        ..kggggggkqqqqqqqqqqqqqqqqqqgggggggk....
        ...kggggkqqqqqqqqqqqqqqqqqqqggggggggk...
        ....kkggkqggqqqggqqqggqqqggqggggggggk...
        ......kgkgggggggggggggggggggggggggggk...
        .......kgggggggggggggggggggggggggggggk..
        .......kgggggggggggggggggggggggwwwwwwk..
        .......kgggggggggggggggggggggggwwwwwwk..
        ........kggggggggggggggggggggggwwwwwkk..
        ........kgwwwwwwggwwggwwggwwgwwwwwwwkek.
        ........kwwkwwwwkwwwwwwwwwwwkwwwwkwwkeek
        .........kwkwwwwkwwwwwwwwwwwkwwwwkwkeeek
        ..........kkwwwwkwwwwwwwwwwwkwwwwkkeeeek
        ...........kwwwwkkkkkkkkkkkkkwwwwkkeeeek
        ...........kwwwwk...........kwwwwkkeeeek
        ...........kwwwwk...........kwwwwkkeeeek
        ...........kwwwwk...........kwwwwkkeeeek
        ...........kwwwwk...........kwwwwkkeeeek
        ...........kwwwwk...........kwwwwkkeeeek
        ............kwwk.............kwwk..keek.
        .............kk...............kk....kk..
        """)

    static let huskyBodySit0 = Layer(x: 5, y: 14, """
        .......................kkkkk....
        .......kkk............kqqqqqk...
        ....kkkwwwk..........kqqqqqqqk..
        ..kkwwwwwwk.........kqqqwwwwwqk.
        .kwwwwwwwwk........kqqqwwwwwwwqk
        .kwwwwwwwk........kqqqgwwwwwwwgk
        kwwwwwwwk.......kkqqqggwwwwwwwgk
        .kggggggk.....kkqqqqggwwwwwwwwwk
        .kggggggk...kkqqqqqgggwwwwwwwwwk
        .kggggggk..kqqqqqgggggwwwwwwwwwk
        .kggggggk.kqqqqgggggggwwwwwwwwwk
        .kgggggggkqqqgggggggggwwwwwwwwwk
        .kgggggggkqqggggggdddkwwkwwkwwkk
        ..kggggggkqgggggggggkwwwwkkwwwwk
        ..kgggggkqqgggggggggkwwwwkkwwwwk
        ...kgggggkqgggggggggkwwwwkkwwwwk
        ....kkgggkggggggggggkwwwwkkwwwwk
        ......kggkqgggggggkkkwwwwkkwwwwk
        .......kggkggggggkwwkwwwwkkwwwwk
        ........kkgkggggkwwwkwwwwkkwwwwk
        ..........k.kkgggkwwwkwwkggkwwk.
        ..............kkkkkkkkkkkkkkkk..
        """)

    static let huskyBodySit1 = Layer(x: 7, y: 14, """
        .....................kkkkk....
        ....kkkkkkk.........kqqqqqk...
        ..kkwwwwwwwk.......kqqqqqqqk..
        .kwwwwwwwwwk......kqqqwwwwwqk.
        .kwwwwwwwwwk.....kqqqwwwwwwwqk
        kwwwwwwwwwk.....kqqqgwwwwwwwgk
        kwwwwwwwkk....kkqqqggwwwwwwwgk
        kgggggggk...kkqqqqggwwwwwwwwwk
        kgggggggk.kkqqqqqgggwwwwwwwwwk
        kgggggggkkqqqqqgggggwwwwwwwwwk
        kgggggggkqqqqgggggggwwwwwwwwwk
        kggggggkqqqgggggggggwwwwwwwwwk
        .kgggggkqqggggggdddkwwkwwkwwkk
        .kgggggkqgggggggggkwwwwkkwwwwk
        ..kgggkqqgggggggggkwwwwkkwwwwk
        ...kgggkqgggggggggkwwwwkkwwwwk
        ....kggkggggggggggkwwwwkkwwwwk
        .....kgkqgggggggkkkwwwwkkwwwwk
        .....kggkggggggkwwkwwwwkkwwwwk
        ......kkgkggggkwwwkwwwwkkwwwwk
        ........k.kkgggkwwwkwwkggkwwk.
        ............kkkkkkkkkkkkkkkk..
        """)

    static let huskyBodySit2 = Layer(x: 8, y: 14, """
        ....................kkkkk....
        .....kk............kqqqqqk...
        ...kkwwkkkkk......kqqqqqqqk..
        ..kwwwwwwwwwk....kqqqwwwwwqk.
        ..kwwwwwwwwwk...kqqqwwwwwwwqk
        .kwwwwwwwwwwk..kqqqgwwwwwwwgk
        .kwwwwwwwwkk.kkqqqggwwwwwwwgk
        .kggggggkk.kkqqqqggwwwwwwwwwk
        .kggggggkkkqqqqqgggwwwwwwwwwk
        .kggggggkqqqqqgggggwwwwwwwwwk
        .kgggggkqqqqgggggggwwwwwwwwwk
        kgggggkqqqgggggggggwwwwwwwwwk
        .kggggkqqggggggdddkwwkwwkwwkk
        .kggggkqgggggggggkwwwwkkwwwwk
        ..kggkqqgggggggggkwwwwkkwwwwk
        ..kgggkqgggggggggkwwwwkkwwwwk
        ...kggkggggggggggkwwwwkkwwwwk
        ....kgkqgggggggkkkwwwwkkwwwwk
        .....kgkggggggkwwkwwwwkkwwwwk
        ......kgkggggkwwwkwwwwkkwwwwk
        .......k.kkgggkwwwkwwkggkwwk.
        ...........kkkkkkkkkkkkkkkk..
        """)

    static let huskyBodySleep0 = Layer(x: 8, y: 22, """
        ........kkkkkkkkkkkkkkkkkk...................
        .....kkkqqqqqqqqqqqqqqqgggkkk................
        ....kqqqqqqqqqqqqqqqqqqggggggk...............
        ...kqqqqqqqqqqqqqqqqqqqgggggggk..............
        ..kqkqqqqqqqqqqqqqqqqqqggggggggk.............
        ..kkgkgggggggggggggggggggggggggk.............
        ..kgggkggggggggggggggggggggggggk.............
        .kgggggkkkkkkkgggggggggggggggggk.............
        .kgggggggggggwkkkkgggggggggggggk.............
        kggggggggggggwwwwwkgkkkkkkkkgggkkkkkkkkkkkk..
        kggggggggggggwwwwwwkwwwwwwwwkwkwwwwwwwwwwwwk.
        kggggggggggggwwwwwkwwwwwwwwwwkwwwwwwwwwwwwwwk
        .kgggggggggggwkkkkwkwwwwwwwwk.kwwwwwwwwwwwwk.
        ..kkkkkkkkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk..
        """)

    static let huskyBodySleep1 = Layer(x: 8, y: 21, """
        ........kkkkkkkkkkkkkkkkkk...................
        .....kkkqqqqqqqqqqqqqqqgggkkk................
        ....kqqqqqqqqqqqqqqqqqqggggggk...............
        ...kqqqqqqqqqqqqqqqqqqqgggggggk..............
        ..kqqqqqqqqqqqqqqqqqqqqggggggggk.............
        ..kgkggggggggggggggggggggggggggk.............
        ..kkgkgggggggggggggggggggggggggk.............
        .kkgggkgggggggggggggggggggggggggk............
        .kgggggkkkkkkkgggggggggggggggggk.............
        .kgggggggggggwkkkkgggggggggggggk.............
        kggggggggggggwwwwwkgkkkkkkkkgggkkkkkkkkkkkk..
        kggggggggggggwwwwwwkwwwwwwwwkwkwwwwwwwwwwwwk.
        kggggggggggggwwwwwkwwwwwwwwwwkwwwwwwwwwwwwwwk
        .kgggggggggggwkkkkwkwwwwwwwwk.kwwwwwwwwwwwwk.
        ..kkkkkkkkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk..
        """)

    static let huskyBodyHeld0 = Layer(x: 16, y: 13, """
        ....kkkkkkk...............
        ..kkwwwwwwwk..............
        .kwwwwwwwwwkkkkkk.........
        .kwwwwwwwkkkwwwwwkkk......
        kwwwwwwwkggwwwwwwwggk.....
        kwwwwwwkgggwwwwwwwgggk....
        kgggggkkgggwwwwwwwgggkk...
        kggggkwkgggwwwwwwwgggkwk..
        kgggkwwwkggwwwwwwwggkwwwk.
        kggkwwwwwkgwwwwwwwgkwwwwwk
        kggkwwwwwkgwwwwwwwgkwwwwwk
        .kgkwwwwwkgwwwwwwwgkwwwwwk
        .kgkwwwwwkgwwwwwwwgkwwwwwk
        ..kkwwwwwkgwwwwwwwgkwwwwwk
        ...kkwwwkwkwwwwwwwkwkwwwk.
        ....kkwkwwwkwwwwwkwwwkwk..
        .....kkwwwwwkgggkwwwwwk...
        .....kkwwwwwkgggkwwwwwk...
        ......kwwwwwkkkkkwwwwwk...
        ......kwwwwwk...kwwwwwk...
        .......kwwwk.....kwwwk....
        ........kwk.......kwk.....
        .........k.........k......
        """)

    static let huskyHeads: [String: Layer] = [
        "open": huskyHeadOpen,
        "closed": huskyHeadClosed,
        "happy": huskyHeadHappy,
        "pant": huskyHeadPant,
        "openHat": huskyHeadOpenHat,
        "closedHat": huskyHeadClosedHat,
        "happyHat": huskyHeadHappyHat,
        "pantHat": huskyHeadPantHat,
    ]

    static let huskyFrames: [String: [Frame]] = [
        "walk": [
            Frame(body: huskyBodyWalk0, head: "open", headX: 40, headY: 6, showsNeck: true),
            Frame(body: huskyBodyWalk1, head: "open", headX: 40, headY: 5, showsNeck: true),
            Frame(body: huskyBodyWalk2, head: "open", headX: 40, headY: 6, showsNeck: true),
            Frame(body: huskyBodyWalk3, head: "open", headX: 40, headY: 5, showsNeck: true),
        ],
        "run": [
            Frame(body: huskyBodyWalk0, head: "pant", headX: 40, headY: 6, showsNeck: true),
            Frame(body: huskyBodyWalk1, head: "pant", headX: 40, headY: 5, showsNeck: true),
            Frame(body: huskyBodyWalk2, head: "pant", headX: 40, headY: 6, showsNeck: true),
            Frame(body: huskyBodyWalk3, head: "pant", headX: 40, headY: 5, showsNeck: true),
        ],
        "sit": [
            Frame(body: huskyBodySit0, head: "open", headX: 31, headY: 3, showsNeck: true),
            Frame(body: huskyBodySit1, head: "open", headX: 31, headY: 3, showsNeck: true),
            Frame(body: huskyBodySit2, head: "open", headX: 31, headY: 3, showsNeck: true),
            Frame(body: huskyBodySit1, head: "open", headX: 31, headY: 3, showsNeck: true),
        ],
        "pant": [
            Frame(body: huskyBodySit0, head: "pant", headX: 31, headY: 3, showsNeck: true),
            Frame(body: huskyBodySit1, head: "pant", headX: 31, headY: 3, showsNeck: true),
            Frame(body: huskyBodySit2, head: "pant", headX: 31, headY: 3, showsNeck: true),
            Frame(body: huskyBodySit1, head: "pant", headX: 31, headY: 3, showsNeck: true),
        ],
        "blink": [
            Frame(body: huskyBodySit1, head: "closed", headX: 31, headY: 3, showsNeck: true),
        ],
        "happy": [
            Frame(body: huskyBodySit0, head: "happy", headX: 31, headY: 3, showsNeck: true),
            Frame(body: huskyBodySit1, head: "happy", headX: 31, headY: 3, showsNeck: true),
            Frame(body: huskyBodySit2, head: "happy", headX: 31, headY: 3, showsNeck: true),
            Frame(body: huskyBodySit1, head: "happy", headX: 31, headY: 3, showsNeck: true),
        ],
        "sleep": [
            Frame(body: huskyBodySleep0, head: "closed", headX: 37, headY: 14, showsNeck: false),
            Frame(body: huskyBodySleep1, head: "closed", headX: 37, headY: 14, showsNeck: false),
        ],
        "held": [
            Frame(body: huskyBodyHeld0, head: "open", headX: 30, headY: 2, showsNeck: true),
        ],
    ]

    static let huskyPalette: Palette = [
        "k": 0x343A48,
        "g": 0x8D97A8,
        "w": 0xFFFFFF,
        "d": 0x6E788A,
        "q": 0x6E788A,
        "e": 0xC6CEDA,
        "b": 0x23262F,
        "i": 0x23262F,
        "u": 0x4FB6F2,
        "h": 0xFFFFFF,
        "p": 0xFF9DAA,
        "o": 0xE8788A,
        "c": 0xD8434E,
        "y": 0xFFD45A,
        "v": 0x8DA046,
        "V": 0x687A2C,
        "r": 0xE2383F,
        "R": 0xFFE3DA,
    ]

    static let akitaHeadOpen = Layer(x: -11, y: 0, """
        ....kk...........kk....
        ...kggk.........kggk...
        ..kgppgk.......kgppgk..
        ..kgpppgkkkkkkkgpppgk..
        .kggppgggggggggggppggk.
        .kgggggggggggggggggggk.
        kgggggggggggggggggggggk
        kgggggwwwgggggwwwgggggk
        kgggggwwwgggggwwwgggggk
        kggggiigggggggggiiggggk
        kgggihhigggwgggihhigggk
        kgggihuiggwwwggihuigggk
        kwwgiuuigwwwwwgiuuigwwk
        kwwwwiiwwwwwwwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwbbbwwwwwwwwk.
        .kwwwwwwwwwbwwwwwwwwwk.
        ..kwwwwwbwwbwwbwwwwwk..
        ...kwwwwwbbwbbwwwwwk...
        ....kkwwwwwwwwwwwkk....
        ......kkkkkkkkkkk......
        """)

    static let akitaHeadClosed = Layer(x: -11, y: 0, """
        ....kk...........kk....
        ...kggk.........kggk...
        ..kgppgk.......kgppgk..
        ..kgpppgkkkkkkkgpppgk..
        .kggppgggggggggggppggk.
        .kgggggggggggggggggggk.
        kgggggggggggggggggggggk
        kgggggwwwgggggwwwgggggk
        kgggggwwwgggggwwwgggggk
        kgggggggggggggggggggggk
        kggggggggggwggggggggggk
        kgggggggggwwwgggggggggk
        kwwgiggigwwwwwgiggigwwk
        kwwwwiiwwwwwwwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwbbbwwwwwwwwk.
        .kwwwwwwwwwbwwwwwwwwwk.
        ..kwwwwwbwwbwwbwwwwwk..
        ...kwwwwwbbwbbwwwwwk...
        ....kkwwwwwwwwwwwkk....
        ......kkkkkkkkkkk......
        """)

    static let akitaHeadHappy = Layer(x: -11, y: 0, """
        ....kk...........kk....
        ...kggk.........kggk...
        ..kgppgk.......kgppgk..
        ..kgpppgkkkkkkkgpppgk..
        .kggppgggggggggggppggk.
        .kgggggggggggggggggggk.
        kgggggggggggggggggggggk
        kgggggwwwgggggwwwgggggk
        kgggggwwwgggggwwwgggggk
        kgggggggggggggggggggggk
        kggggggggggwggggggggggk
        kggggiigggwwwgggiiggggk
        kwwgiggigwwwwwgiggigwwk
        kwwwwwwwwwwwwwwwwwwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwbbbwwwwwwwwk.
        .kwwwwwwwwwbwwwwwwwwwk.
        ..kwwwwwbwwbwwbwwwwwk..
        ...kwwwwwkpppkwwwwwk...
        ....kkwwwkpopkwwwkk....
        ......kkkkpopkkkk......
        .........kpppk.........
        ..........kkk..........
        """)

    static let akitaHeadPant = Layer(x: -11, y: 0, """
        ....kk...........kk....
        ...kggk.........kggk...
        ..kgppgk.......kgppgk..
        ..kgpppgkkkkkkkgpppgk..
        .kggppgggggggggggppggk.
        .kgggggggggggggggggggk.
        kgggggggggggggggggggggk
        kgggggwwwgggggwwwgggggk
        kgggggwwwgggggwwwgggggk
        kggggiigggggggggiiggggk
        kgggihhigggwgggihhigggk
        kgggihuiggwwwggihuigggk
        kwwgiuuigwwwwwgiuuigwwk
        kwwwwiiwwwwwwwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwbbbwwwwwwwwk.
        .kwwwwwwwwwbwwwwwwwwwk.
        ..kwwwwwbwwbwwbwwwwwk..
        ...kwwwwwkpppkwwwwwk...
        ....kkwwwkpopkwwwkk....
        ......kkkkpopkkkk......
        .........kpppk.........
        ..........kkk..........
        """)

    static let akitaHeadOpenHat = Layer(x: -11, y: 3, """
        ......kkkkkkkkkkk......
        ....kkgggggggggggkk....
        ..kkgggggggggggggggkk..
        kgggggggggggggggggggggk
        kgggggwwwgggggwwwgggggk
        kgggggwwwgggggwwwgggggk
        kggggiigggggggggiiggggk
        kgggihhigggwgggihhigggk
        kgggihuiggwwwggihuigggk
        kwwgiuuigwwwwwgiuuigwwk
        kwwwwiiwwwwwwwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwbbbwwwwwwwwk.
        .kwwwwwwwwwbwwwwwwwwwk.
        ..kwwwwwbwwbwwbwwwwwk..
        ...kwwwwwbbwbbwwwwwk...
        ....kkwwwwwwwwwwwkk....
        ......kkkkkkkkkkk......
        """)

    static let akitaHeadClosedHat = Layer(x: -11, y: 3, """
        ......kkkkkkkkkkk......
        ....kkgggggggggggkk....
        ..kkgggggggggggggggkk..
        kgggggggggggggggggggggk
        kgggggwwwgggggwwwgggggk
        kgggggwwwgggggwwwgggggk
        kgggggggggggggggggggggk
        kggggggggggwggggggggggk
        kgggggggggwwwgggggggggk
        kwwgiggigwwwwwgiggigwwk
        kwwwwiiwwwwwwwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwbbbwwwwwwwwk.
        .kwwwwwwwwwbwwwwwwwwwk.
        ..kwwwwwbwwbwwbwwwwwk..
        ...kwwwwwbbwbbwwwwwk...
        ....kkwwwwwwwwwwwkk....
        ......kkkkkkkkkkk......
        """)

    static let akitaHeadHappyHat = Layer(x: -11, y: 3, """
        ......kkkkkkkkkkk......
        ....kkgggggggggggkk....
        ..kkgggggggggggggggkk..
        kgggggggggggggggggggggk
        kgggggwwwgggggwwwgggggk
        kgggggwwwgggggwwwgggggk
        kgggggggggggggggggggggk
        kggggggggggwggggggggggk
        kggggiigggwwwgggiiggggk
        kwwgiggigwwwwwgiggigwwk
        kwwwwwwwwwwwwwwwwwwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwbbbwwwwwwwwk.
        .kwwwwwwwwwbwwwwwwwwwk.
        ..kwwwwwbwwbwwbwwwwwk..
        ...kwwwwwkpppkwwwwwk...
        ....kkwwwkpopkwwwkk....
        ......kkkkpopkkkk......
        .........kpppk.........
        ..........kkk..........
        """)

    static let akitaHeadPantHat = Layer(x: -11, y: 3, """
        ......kkkkkkkkkkk......
        ....kkgggggggggggkk....
        ..kkgggggggggggggggkk..
        kgggggggggggggggggggggk
        kgggggwwwgggggwwwgggggk
        kgggggwwwgggggwwwgggggk
        kggggiigggggggggiiggggk
        kgggihhigggwgggihhigggk
        kgggihuiggwwwggihuigggk
        kwwgiuuigwwwwwgiuuigwwk
        kwwwwiiwwwwwwwwwiiwwwwk
        kwwwwwwwwwbbbwwwwwwwwwk
        .kwwwwwwwwbbbwwwwwwwwk.
        .kwwwwwwwwwbwwwwwwwwwk.
        ..kwwwwwbwwbwwbwwwwwk..
        ...kwwwwwkpppkwwwwwk...
        ....kkwwwkpopkwwwkk....
        ......kkkkpopkkkk......
        .........kpppk.........
        ..........kkk..........
        """)

    static let akitaCollar = Layer(x: -8, y: 19, """
        .kkkkkkkkkkkkkkk.
        kccccccccccccccck
        kccccccckkcccccck
        .kkkkkkkyykkkkkk.
        .......kyyk......
        ........kk.......
        """)

    static let akitaBandana = Layer(x: -8, y: 19, """
        .kkkkkkkkkkkkkkk.
        krrrrrrrrrrrrrrrk
        krrrrRrrrrRrrrrrk
        .krrrrrrrrrrrrrk.
        ..krrrrrRrrRrrk..
        ...krrRrrrrrrk...
        ....krrrrrrrk....
        .....krrrrrk.....
        ......krrrk......
        .......kkk.......
        """)

    static let akitaRibbon = Layer(x: -4, y: 20, """
        .kkk.kkk.
        kvvvkvvvk
        kvVvvvVvk
        .kkvvvkk.
        .kvvkvvk.
        .kvVkVvk.
        kvvk.kvvk
        .kk...kk.
        """)

    static let akitaStraps = Layer(x: -11, y: 9, """
        kvV.................Vvk
        kvV.................Vvk
        kvV.................Vvk
        kvV.................Vvk
        kvV.................Vvk
        kvV.................Vvk
        .kvV...............Vvk.
        .kvV...............Vvk.
        ..kvV.............Vvk..
        ...kvV...........Vvk...
        ....kvV.........Vvk....
        """)

    static let akitaBodyWalk0 = Layer(x: 11, y: 7, """
        .....kkk.......................
        ...kkgggkk.....................
        ..kgggggggk....................
        .kggggwggggk...................
        .kgggwwwwggk...................
        kgggwwwwwwggk..................
        kggwwwgdwwwgk..................
        kgggwgddwwwgk..................
        .kgggddgwwgkkkkkkkkkkkkkk......
        .kgggggwwwgkgggggggggggggkkk...
        ..kgggggwgkgggggggggggggggggk..
        .kgkgggggkgggggggggggggggggggk.
        .kggkgggkggggggggggggggggggggk.
        .kgggkgkgggggggggggggggggggggk.
        kgggggkggggggggggggggggwwwwwwwk
        kggggggggggggggggggggggwwwwwwwk
        kggggggggggggggggggggggwwwwwwwk
        .kgggggggggggggggggggggwwwwwwk.
        .kgwwwwwgggggggggggggggwwwwwwk.
        .kkwwwwwkwwwwwwwwwwwwwkwwwwwkkk
        ..kwwwwwkwwwwwwwwwwwwwkwwwwwkek
        ..kwwwwwkwwwwwwwwwwwwwkwwwwwkek
        ..kwwwwwkkkkkkkkkkkkkkkwwwwwkek
        ..kwwwwwkeeek.........kwwwwwkek
        ..kwwwwwkeeek.........kwwwwwkek
        ..kwwwwwkeeek.........kwwwwwkek
        ..kwwwwwkeek..........kwwwwwkk.
        ...kwwwkkkk............kwwwkk..
        ....kkk.................kkk....
        """)

    static let akitaBodyWalk1 = Layer(x: 11, y: 6, """
        ......kkk......................
        ....kkgggkk....................
        ...kgggggggk...................
        ..kggggwggggk..................
        ..kgggwwwwggk..................
        .kgggwwwwwwggk.................
        .kggwwwgdwwwgk.................
        .kgggwgddwwwgk.................
        .kggggddgwwgkkkkkkkkkkkkk......
        .kggggggwwwgkggggggggggggkkk...
        ..kggggggwgkggggggggggggggggk..
        .kgkgggggkkggggggggggggggggggk.
        .kggkgggkggggggggggggggggggggk.
        .kgggkgkgggggggggggggggggggggk.
        kgggggkggggggggggggggggwwwwwwwk
        kggggggggggggggggggggggwwwwwwwk
        kggggggggggggggggggggggwwwwwwwk
        .kgggggggggggggggggggggwwwwwwk.
        .kwwwwgggggggggggggggggwwwwwwk.
        kwwwwwkwwwwwwwwwwwwwwwwwkwwwwwk
        kwwwwwkwwwwwwwwwwwwwwwwwkwwwwwk
        kwwwwwkwwwwwwwwwwwwwwwwwkwwwwwk
        kwwwwwkkkkkkkkkkkkkkkkkkkwwwwwk
        kwwwwwk.keeeeek.......kekwwwwwk
        kwwwwwk.keeeeek.......kekwwwwwk
        kwwwwwk.keeeeek.......kekwwwwwk
        kwwwwwk.keeeeek.......kekwwwwwk
        kwwwwwk.keeeeek.......kekwwwwwk
        .kwwwk...keeek.........kekwwwk.
        ..kkk.....kkk...........kkkkk..
        """)

    static let akitaBodyWalk2 = Layer(x: 11, y: 7, """
        .....kkk.......................
        ...kkgggkk.....................
        ..kgggggggk....................
        .kggggwggggk...................
        .kgggwwwwggk...................
        kgggwwwwwwggk..................
        kggwwwgdwwwgk..................
        kgggwgddwwwgk..................
        .kgggddgwwgkkkkkkkkkkkkkk......
        .kgggggwwwgkgggggggggggggkkk...
        ..kgggggwgkgggggggggggggggggk..
        .kgkgggggkgggggggggggggggggggk.
        .kggkgggkggggggggggggggggggggk.
        .kgggkgkgggggggggggggggggggggk.
        kgggggkggggggggggggggggwwwwwwwk
        kggggggggggggggggggggggwwwwwwwk
        kggggggggggggggggggggggwwwwwwwk
        .kgggggggggggggggggggggwwwwwwk.
        .kgwwwwwgggggggggggggggwwwwwwk.
        .kkwwwwwkwwwwwwwwwwwwwkwwwwwkkk
        ..kwwwwwkwwwwwwwwwwwwwkwwwwwkek
        ..kwwwwwkwwwwwwwwwwwwwkwwwwwkek
        ..kwwwwwkkkkkkkkkkkkkkkwwwwwkek
        ..kwwwwwkeeek.........kwwwwwkek
        ..kwwwwwkeeek.........kwwwwwkek
        ..kwwwwwkeeek.........kwwwwwkek
        ...kwwwkeeeek..........kwwwkeek
        ....kkkkeeek............kkkeek.
        ........kkk...............kkk..
        """)

    static let akitaBodyWalk3 = Layer(x: 10, y: 6, """
        .....kkk..........................
        ...kkgggkk........................
        ..kgggggggk.......................
        .kggggwggggk......................
        .kgggwwwwggk......................
        kgggwwwwwwggk.....................
        kggwwwgdwwwgk.....................
        kgggwgddwwwgk.....................
        .kgggddgwwgkkkkkkkkkkkkkkk........
        .kgggggwwwgkggggggggggggggkkk.....
        ..kgggggwgkggggggggggggggggggk....
        ..kkkgggggkgggggggggggggggggggk...
        ..kggkgggkggggggggggggggggggggk...
        ..kgggkgkgggggggggggggggggggggk...
        .kgggggkggggggggggggggggwwwwwwwk..
        .kggggggggggggggggggggggwwwwwwwk..
        .kggggggggggggggggggggggwwwwwwwk..
        ..kgggggggggggggggggggggwwwwwwkk..
        ..kgggwwwwwgggggggggggwwwwwwwwkek.
        ..kwwkwwwwwkwwwwwwwwwkwwwwwkwwkeek
        ...kwkwwwwwkwwwwwwwwwkwwwwwkwkeeek
        ....kkwwwwwkwwwwwwwwwkwwwwwkkeeeek
        .....kwwwwwkkkkkkkkkkkwwwwwkeeeeek
        .....kwwwwwk.........kwwwwwkeeeeek
        .....kwwwwwk.........kwwwwwkeeeeek
        .....kwwwwwk.........kwwwwwkeeeeek
        .....kwwwwwk.........kwwwwwkeeeeek
        .....kwwwwwk.........kwwwwwkeeeeek
        ......kwwwk...........kwwwk.keeek.
        .......kkk.............kkk...kkk..
        """)

    static let akitaBodySit0 = Layer(x: 7, y: 14, """
        .....................kkkkk....
        .....kkk............kgggggk...
        ...kkgggkk.........kgggggggk..
        ..kgggggggk.......kgggwwwwwgk.
        .kggggwggggk.....kgggwwwwwwwgk
        .kgggwwwwggk....kggggwwwwwwwgk
        kgggwwwwwwggk.kkgggggwwwwwwwgk
        kggwwwgdwwwkkkggggggwwwwwwwwwk
        kgggwgddwwkgggggggggwwwwwwwwwk
        .kgggddgwkggggggggggwwwwwwwwwk
        .kgggggwkgggggggggggwwwwwwwwwk
        ..kggggkggggggggggggwwwwwwwwwk
        ...kkgkgggggggggdddkwwkwwkwwkk
        .....kkgggggggggggkwwwwkkwwwwk
        ......kgggggggggggkwwwwkkwwwwk
        ......kgggggggggggkwwwwkkwwwwk
        ......kgggggggggggkwwwwkkwwwwk
        .......kggggggggkkkwwwwkkwwwwk
        ........kggggggkwwkwwwwkkwwwwk
        .........kggggkwwwkwwwwkkwwwwk
        ..........kggggkwwwkwwkggkwwk.
        ...........kkkkkkkkkkkkkkkkk..
        """)

    static let akitaBodySit1 = Layer(x: 8, y: 14, """
        ....................kkkkk....
        .....kkk...........kgggggk...
        ...kkgggkk........kgggggggk..
        ..kgggggggk......kgggwwwwwgk.
        .kggggwggggk....kgggwwwwwwwgk
        .kgggwwwwggk...kggggwwwwwwwgk
        kgggwwwwwwggkkkgggggwwwwwwwgk
        kggwwwgdwwkkkggggggwwwwwwwwwk
        kgggwgddwkgggggggggwwwwwwwwwk
        .kgggddgkggggggggggwwwwwwwwwk
        .kgggggkgggggggggggwwwwwwwwwk
        ..kgggkggggggggggggwwwwwwwwwk
        ...kgkgggggggggdddkwwkwwkwwkk
        ....kkgggggggggggkwwwwkkwwwwk
        .....kgggggggggggkwwwwkkwwwwk
        .....kgggggggggggkwwwwkkwwwwk
        .....kgggggggggggkwwwwkkwwwwk
        ......kggggggggkkkwwwwkkwwwwk
        .......kggggggkwwkwwwwkkwwwwk
        ........kggggkwwwkwwwwkkwwwwk
        .........kggggkwwwkwwkggkwwk.
        ..........kkkkkkkkkkkkkkkkk..
        """)

    static let akitaBodySit2 = Layer(x: 9, y: 14, """
        ...................kkkkk....
        .....kkk..........kgggggk...
        ...kkgggkk.......kgggggggk..
        ..kgggggggk.....kgggwwwwwgk.
        .kggggwggggk...kgggwwwwwwwgk
        .kgggwwwwggk..kggggwwwwwwwgk
        kgggwwwwwwggkkgggggwwwwwwwgk
        kggwwwgdwkkkggggggwwwwwwwwwk
        kgggwgddkgggggggggwwwwwwwwwk
        kggggddkggggggggggwwwwwwwwwk
        kgggggkgggggggggggwwwwwwwwwk
        .kgggkggggggggggggwwwwwwwwwk
        ..kgkgggggggggdddkwwkwwkwwkk
        ...kkgggggggggggkwwwwkkwwwwk
        ....kgggggggggggkwwwwkkwwwwk
        ....kgggggggggggkwwwwkkwwwwk
        ....kgggggggggggkwwwwkkwwwwk
        .....kggggggggkkkwwwwkkwwwwk
        ......kggggggkwwkwwwwkkwwwwk
        .......kggggkwwwkwwwwkkwwwwk
        ........kggggkwwwkwwkggkwwk.
        .........kkkkkkkkkkkkkkkkk..
        """)

    static let akitaBodySleep0 = Layer(x: 8, y: 14, """
        .....kkk.....................................
        ...kkgggkk...................................
        ..kgggggggk..................................
        .kggggwggggk.................................
        .kgggwwwwggk.................................
        kgggwwwwwwggk................................
        kggwwwgdwwwgk................................
        kgggwgddwwwgk................................
        .kgggddgwwgkkkkkkkkkkkkkkk...................
        .kgggggwwwgkggggggggggggggkkk................
        ..kgggggwgkggggggggggggggggggk...............
        ...kgggggkggggggggggggggggggggk..............
        ..kgkgggkggggggggggggggggggggggk.............
        ..kggkgkgggggggggggggggggggggggk.............
        ..kgggkgdddddggggggggggggggggggk.............
        ..kgggddgggggddggggggggggggggggk.............
        ..kgggdgggggggdggggggggggggggggk.............
        ..kggdgggggggggdggggkkkkkkkkgggkkkkkkkkkkkk..
        ...kwdwwwwwwwwwdwwwkwwwwwwwwkwkwwwwwwwwwwwwk.
        ....kdwwwwwwwwwdwwkwwwwwwwwwwkwwwwwwwwwwwwwwk
        .....kkkwwwwwwwwwwwkwwwwwwwwk.kwwwwwwwwwwwwk.
        ........kkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk..
        """)

    static let akitaBodySleep1 = Layer(x: 8, y: 13, """
        .....kkk.....................................
        ...kkgggkk...................................
        ..kgggggggk..................................
        .kggggwggggk.................................
        .kgggwwwwggk.................................
        kgggwwwwwwggk................................
        kggwwwgdwwwgk................................
        kgggwgddwwwgk................................
        .kgggddgwwgkkkkkkkkkkkkkkk...................
        .kgggggwwwgkggggggggggggggkkk................
        ..kgggggwgkggggggggggggggggggk...............
        ...kgggggkggggggggggggggggggggk..............
        ..kgkgggkggggggggggggggggggggggk.............
        ..kggkgkgggggggggggggggggggggggk.............
        ..kgggkggggggggggggggggggggggggk.............
        .kggggggdddddgggggggggggggggggggk............
        ..kgggddgggggddggggggggggggggggk.............
        ..kgggdgggggggdggggggggggggggggk.............
        ..kggdgggggggggdggggkkkkkkkkgggkkkkkkkkkkkk..
        ...kwdwwwwwwwwwdwwwkwwwwwwwwkwkwwwwwwwwwwwwk.
        ....kdwwwwwwwwwdwwkwwwwwwwwwwkwwwwwwwwwwwwwwk
        .....kkkwwwwwwwwwwwkwwwwwwwwk.kwwwwwwwwwwwwk.
        ........kkkkkkkkkkkkkkkkkkkk...kkkkkkkkkkkk..
        """)

    static let akitaBodyHeld0 = Layer(x: 18, y: 15, """
        ..........kkkkk.........
        .......kkkwwwwwkkk......
        ......kggwwwwwwwggk.....
        .....kgggwwwwwwwgggk....
        ...kkkgggwwwwwwwgggkk...
        ..kkwkgggwwwwwwwgggkwk..
        .kkwwwkggwwwwwwwggkwwwk.
        .kwwwwwkgwwwwwwwgkwwwwwk
        kkwwwwwkgwwwwwwwgkwwwwwk
        kkwwwwwkgwwwwwwwgkwwwwwk
        kkwwwwwkgwwwwwwwgkwwwwwk
        .kwwwwwkgwwwwwwwgkwwwwwk
        .kkwwwkwkwwwwwwwkwkwwwk.
        ..kkwkwwwkwwwwwkwwwkwk..
        ...kkwwwwwkgggkwwwwwk...
        ....kwwwwwkgggkwwwwwk...
        ....kwwwwwkkkkkwwwwwk...
        ....kwwwwwk...kwwwwwk...
        .....kwwwk.....kwwwk....
        ......kwk.......kwk.....
        .......k.........k......
        """)

    static let akitaHeads: [String: Layer] = [
        "open": akitaHeadOpen,
        "closed": akitaHeadClosed,
        "happy": akitaHeadHappy,
        "pant": akitaHeadPant,
        "openHat": akitaHeadOpenHat,
        "closedHat": akitaHeadClosedHat,
        "happyHat": akitaHeadHappyHat,
        "pantHat": akitaHeadPantHat,
    ]

    static let akitaFrames: [String: [Frame]] = [
        "walk": [
            Frame(body: akitaBodyWalk0, head: "open", headX: 40, headY: 6, showsNeck: true),
            Frame(body: akitaBodyWalk1, head: "open", headX: 40, headY: 5, showsNeck: true),
            Frame(body: akitaBodyWalk2, head: "open", headX: 40, headY: 6, showsNeck: true),
            Frame(body: akitaBodyWalk3, head: "open", headX: 40, headY: 5, showsNeck: true),
        ],
        "run": [
            Frame(body: akitaBodyWalk0, head: "pant", headX: 40, headY: 6, showsNeck: true),
            Frame(body: akitaBodyWalk1, head: "pant", headX: 40, headY: 5, showsNeck: true),
            Frame(body: akitaBodyWalk2, head: "pant", headX: 40, headY: 6, showsNeck: true),
            Frame(body: akitaBodyWalk3, head: "pant", headX: 40, headY: 5, showsNeck: true),
        ],
        "sit": [
            Frame(body: akitaBodySit0, head: "open", headX: 31, headY: 3, showsNeck: true),
            Frame(body: akitaBodySit1, head: "open", headX: 31, headY: 3, showsNeck: true),
            Frame(body: akitaBodySit2, head: "open", headX: 31, headY: 3, showsNeck: true),
            Frame(body: akitaBodySit1, head: "open", headX: 31, headY: 3, showsNeck: true),
        ],
        "pant": [
            Frame(body: akitaBodySit0, head: "pant", headX: 31, headY: 3, showsNeck: true),
            Frame(body: akitaBodySit1, head: "pant", headX: 31, headY: 3, showsNeck: true),
            Frame(body: akitaBodySit2, head: "pant", headX: 31, headY: 3, showsNeck: true),
            Frame(body: akitaBodySit1, head: "pant", headX: 31, headY: 3, showsNeck: true),
        ],
        "blink": [
            Frame(body: akitaBodySit1, head: "closed", headX: 31, headY: 3, showsNeck: true),
        ],
        "happy": [
            Frame(body: akitaBodySit0, head: "happy", headX: 31, headY: 3, showsNeck: true),
            Frame(body: akitaBodySit1, head: "happy", headX: 31, headY: 3, showsNeck: true),
            Frame(body: akitaBodySit2, head: "happy", headX: 31, headY: 3, showsNeck: true),
            Frame(body: akitaBodySit1, head: "happy", headX: 31, headY: 3, showsNeck: true),
        ],
        "sleep": [
            Frame(body: akitaBodySleep0, head: "closed", headX: 37, headY: 14, showsNeck: false),
            Frame(body: akitaBodySleep1, head: "closed", headX: 37, headY: 14, showsNeck: false),
        ],
        "held": [
            Frame(body: akitaBodyHeld0, head: "open", headX: 30, headY: 2, showsNeck: true),
        ],
    ]

    static let akitaPalette: Palette = [
        "k": 0x7A4426,
        "g": 0xF0A765,
        "w": 0xFFF8EE,
        "d": 0xD98845,
        "e": 0xE6D3C2,
        "b": 0x33201C,
        "i": 0x33201C,
        "u": 0x33201C,
        "h": 0xFFFFFF,
        "p": 0xFF9AA5,
        "o": 0xE8707F,
        "c": 0x4B7BD1,
        "y": 0xFFD45A,
        "v": 0x8DA046,
        "V": 0x687A2C,
        "r": 0xE2383F,
        "R": 0xFFE3DA,
    ]

    static let pugHeadOpen = Layer(x: -12, y: 0, """
        ........kkkkkkkkk........
        ......kkgggggggggkk......
        ...kkkgggggggggggggkkk...
        .kkmmkggggdddddggggkmmkk.
        kmmmmkgggggggggggggkmmmmk
        kmmmmkgggdddddddgggkmmmmk
        kmmmkgggggggggggggggkmmmk
        kmmmkiigggggdgggggiikmmmk
        .kmmihhiggggmggggihhimmk.
        ..kkihuiggggmggggihuikk..
        ..kgiuuigggmmmgggiuuigk..
        ..kggiigggmmmmmgggiiggk..
        ...kggggmmmbbbmmmggggk...
        ...kgggmmmmbbbmmmmgggk...
        ...kggmmmmmmbmmmmmmggk...
        ....kgmmmbmmbmmbmmmgk....
        ....kgmmmmbbmbbmmmmgk....
        .....kkmmmmmmmmmmmkk.....
        .......kkkkkkkkkkk.......
        """)

    static let pugHeadClosed = Layer(x: -12, y: 0, """
        ........kkkkkkkkk........
        ......kkgggggggggkk......
        ...kkkgggggggggggggkkk...
        .kkmmkggggdddddggggkmmkk.
        kmmmmkgggggggggggggkmmmmk
        kmmmmkgggdddddddgggkmmmmk
        kmmmkgggggggggggggggkmmmk
        kmmmkgggggggdgggggggkmmmk
        .kmmkgggggggmgggggggkmmk.
        ..kkggggggggmggggggggkk..
        ..kgiggigggmmmgggiggigk..
        ..kggiigggmmmmmgggiiggk..
        ...kggggmmmbbbmmmggggk...
        ...kgggmmmmbbbmmmmgggk...
        ...kggmmmmmmbmmmmmmggk...
        ....kgmmmbmmbmmbmmmgk....
        ....kgmmmmbbmbbmmmmgk....
        .....kkmmmmmmmmmmmkk.....
        .......kkkkkkkkkkk.......
        """)

    static let pugHeadHappy = Layer(x: -12, y: 0, """
        ........kkkkkkkkk........
        ......kkgggggggggkk......
        ...kkkgggggggggggggkkk...
        .kkmmkggggdddddggggkmmkk.
        kmmmmkgggggggggggggkmmmmk
        kmmmmkgggdddddddgggkmmmmk
        kmmmkgggggggggggggggkmmmk
        kmmmkgggggggdgggggggkmmmk
        .kmmkgggggggmgggggggkmmk.
        ..kkgiigggggmgggggiigkk..
        ..kgiggigggmmmgggiggigk..
        ..kgggggggmmmmmgggggggk..
        ...kggggmmmbbbmmmggggk...
        ...kgggmmmmbbbmmmmgggk...
        ...kggmmmmmmbmmmmmmggk...
        ....kgmmmbmmbmmbmmmgk....
        ....kgmmmmkpppkmmmmgk....
        .....kkmmmkpopkmmmkk.....
        .......kkkkpopkkkk.......
        ..........kpppk..........
        ...........kkk...........
        """)

    static let pugHeadPant = Layer(x: -12, y: 0, """
        ........kkkkkkkkk........
        ......kkgggggggggkk......
        ...kkkgggggggggggggkkk...
        .kkmmkggggdddddggggkmmkk.
        kmmmmkgggggggggggggkmmmmk
        kmmmmkgggdddddddgggkmmmmk
        kmmmkgggggggggggggggkmmmk
        kmmmkiigggggdgggggiikmmmk
        .kmmihhiggggmggggihhimmk.
        ..kkihuiggggmggggihuikk..
        ..kgiuuigggmmmgggiuuigk..
        ..kggiigggmmmmmgggiiggk..
        ...kggggmmmbbbmmmggggk...
        ...kgggmmmmbbbmmmmgggk...
        ...kggmmmmmmbmmmmmmggk...
        ....kgmmmbmmbmmbmmmgk....
        ....kgmmmmkpppkmmmmgk....
        .....kkmmmkpopkmmmkk.....
        .......kkkkpopkkkk.......
        ..........kpppk..........
        ...........kkk...........
        """)

    static let pugHeadTilt = Layer(x: -12, y: -1, """
        ........kk...............
        ...kk.kkggkkkkk..........
        .kkmmkgggggggggkk........
        kmmmmkgggggggggggkk......
        kmmmmkggggdddddggggk.....
        kmmmkkgggdgggggggggkkk...
        kmmmkgggggdddddggggkmmkk.
        .kmmiiiggggggggdgggkmmmmk
        ..kkihhiggggdgggggggmmmmk
        ..kgihuiggggmgggggiikmmmk
        ..kgguuiggggmggggihhkmmmk
        ...kgiiggggmmmgggihuimmk.
        ...kggggmmmmmmmggiuuikk..
        ...kgggmmmmbbbmgggiiigk..
        ....kgmmmmmbbbmmmgggggk..
        ....kgmmmbmmbmmmmmgggk...
        .....gmmmmmmbmmmmmmggk...
        .....kkmmmbbmbbbmmmggk...
        .......kkkmmmmmmmmmgk....
        ..........kkkkkmmmkkk....
        ...............kkk.......
        """)

    static let pugCollar = Layer(x: -8, y: 17, """
        .kkkkkkkkkkkkkkk.
        kccccccccccccccck
        kccccccckkcccccck
        .kkkkkkkyykkkkkk.
        .......kyyk......
        ........kk.......
        """)

    static let pugBandana = Layer(x: -8, y: 17, """
        .kkkkkkkkkkkkkkk.
        krrrrrrrrrrrrrrrk
        krrrrRrrrrRrrrrrk
        .krrrrrrrrrrrrrk.
        ..krrrrrRrrRrrk..
        ...krrRrrrrrrk...
        ....krrrrrrrk....
        .....krrrrrk.....
        ......krrrk......
        .......kkk.......
        """)

    static let pugRibbon = Layer(x: -4, y: 18, """
        .kkk.kkk.
        kvvvkvvvk
        kvVvvvVvk
        .kkvvvkk.
        .kvvkvvk.
        .kvVkVvk.
        kvvk.kvvk
        .kk...kk.
        """)

    static let pugStraps = Layer(x: -10, y: 9, """
        kvV...............Vvk
        kvV...............Vvk
        kvV...............Vvk
        .kvV.............Vvk.
        .kvV.............Vvk.
        .kvV.............Vvk.
        ..kvV...........Vvk..
        ..kvV...........Vvk..
        ...kvV.........Vvk...
        """)

    static let pugBodyWalk0 = Layer(x: 12, y: 13, """
        ...kkk........................
        ..kgggk.......................
        .kgddggk......................
        kgdggdggk.....................
        kgdgddggkkkkkkkkkkkkkkkk......
        kgggggggkgggggggggggggggkkk...
        .kgddggkgggggggggggggggggggk..
        ..kgggkgggggggggggggggggggggk.
        ...kkkggggggggggggggggggggggk.
        ...kggggggggggggggggggggggggk.
        ..kggggggggggggggggggggggggggk
        ..kggggggggggggggggggggggggggk
        ...kggggggggggggggggggggggggk.
        ...kggggggggggggggggggggggggk.
        ...kkggggkggggggggggggkggggkkk
        ....kggggkddddddddddddkggggkdk
        ....kggggkddddddddddddkggggkdk
        ....kggggkkkkkkkkkkkkkkggggkdk
        ....kggggkdddk........kggggkdk
        ....kggggkdddk........kggggkdk
        ....kggggkddk.........kggggkk.
        .....kggk.kk...........kggkk..
        ......kk................kk....
        """)

    static let pugBodyWalk1 = Layer(x: 13, y: 12, """
        ...kkk.......................
        ..kgggk......................
        .kgddggk.....................
        kgdggdggk....................
        kgdgddggkkkkkkkkkkkkkkk......
        kgggggggkggggggggggggggkkk...
        .kgddggkggggggggggggggggggk..
        ..kgggkggggggggggggggggggggk.
        ..kkkkgggggggggggggggggggggk.
        ..kggggggggggggggggggggggggk.
        .kggggggggggggggggggggggggggk
        .kggggggggggggggggggggggggggk
        ..kggggggggggggggggggggggggk.
        ..kggggggggggggggggggggggggk.
        .kggggkggggggggggggggggkggggk
        .kggggkddddddddddddddddkggggk
        .kggggkddddddddddddddddkggggk
        .kggggkkkkkkkkkkkkkkkkkkggggk
        .kggggk..kddddk......kdkggggk
        .kggggk..kddddk......kdkggggk
        .kggggk..kddddk......kdkggggk
        .kggggk..kddddk......kdkggggk
        ..kggk....kddk........kdkggk.
        ...kk......kk..........kkkk..
        """)

    static let pugBodyWalk2 = Layer(x: 12, y: 13, """
        ...kkk........................
        ..kgggk.......................
        .kgddggk......................
        kgdggdggk.....................
        kgdgddggkkkkkkkkkkkkkkkk......
        kgggggggkgggggggggggggggkkk...
        .kgddggkgggggggggggggggggggk..
        ..kgggkgggggggggggggggggggggk.
        ...kkkggggggggggggggggggggggk.
        ...kggggggggggggggggggggggggk.
        ..kggggggggggggggggggggggggggk
        ..kggggggggggggggggggggggggggk
        ...kggggggggggggggggggggggggk.
        ...kggggggggggggggggggggggggk.
        ...kkggggkggggggggggggkggggkkk
        ....kggggkddddddddddddkggggkdk
        ....kggggkddddddddddddkggggkdk
        ....kggggkkkkkkkkkkkkkkggggkdk
        ....kggggkdddk........kggggkdk
        ....kggggkdddk........kggggkdk
        .....kggkddddk.........kggkddk
        ......kk.kddk...........kkddk.
        ..........kk..............kk..
        """)

    static let pugBodyWalk3 = Layer(x: 11, y: 12, """
        ...kkk...........................
        ..kgggk..........................
        .kgddggk.........................
        kgdggdggk........................
        kgdgddggkkkkkkkkkkkkkkkkk........
        kgggggggkggggggggggggggggkkk.....
        .kgddggkggggggggggggggggggggk....
        ..kgggkggggggggggggggggggggggk...
        ...kkkgggggggggggggggggggggggk...
        ....kggggggggggggggggggggggggk...
        ...kggggggggggggggggggggggggggk..
        ...kggggggggggggggggggggggggggk..
        ....kggggggggggggggggggggggggkk..
        ....kggggggggggggggggggggggggkdk.
        ....kggkggggkggggggggkggggkggkddk
        .....kdkggggkddddddddkggggkdkdddk
        ......kkggggkddddddddkggggkkddddk
        .......kggggkkkkkkkkkkggggkkddddk
        .......kggggk........kggggkkddddk
        .......kggggk........kggggkkddddk
        .......kggggk........kggggkkddddk
        .......kggggk........kggggkkddddk
        ........kggk..........kggk..kddk.
        .........kk............kk....kk..
        """)

    static let pugBodySit0 = Layer(x: 9, y: 14, """
        ..................kkkkk....
        .................kgggggk...
        ................kgggggggk..
        ...............kgggggggggk.
        ..............kgggggggggggk
        .............kggggggggggggk
        ............kgggggggggggggk
        ...kkk....kkggggggggggggggk
        ..kgggk.kkggggggggggggggggk
        .kgddggkggggggggggggggggggk
        kgdggdkgggggggggggggggggggk
        kgdgddkgggggggggggggggggggk
        kggggkggggggggddkggkggkggkk
        .kgddkgggggggggkggggkkggggk
        ..kggkgggggggggkggggkkggggk
        ...kkkgggggggggkggggkkggggk
        .....kgggggggggkggggkkggggk
        ......kgggggggkkggggkkggggk
        ......kggggggkgkggggkkggggk
        .......kggggkggkggggkkggggk
        ........kkgggkggkggkkgkggk.
        ..........kkkkkkkkkkkkkkk..
        """)

    static let pugBodySit1 = Layer(x: 10, y: 14, """
        .................kkkkk....
        ................kgggggk...
        ...............kgggggggk..
        ..............kgggggggggk.
        .............kgggggggggggk
        ............kggggggggggggk
        ...........kgggggggggggggk
        ...kkk...kkggggggggggggggk
        ..kgggkkkggggggggggggggggk
        .kgddgkggggggggggggggggggk
        kgdggkgggggggggggggggggggk
        kgdgdkgggggggggggggggggggk
        kgggkggggggggddkggkggkggkk
        .kgdkgggggggggkggggkkggggk
        ..kgkgggggggggkggggkkggggk
        ...kkgggggggggkggggkkggggk
        ....kgggggggggkggggkkggggk
        .....kgggggggkkggggkkggggk
        .....kggggggkgkggggkkggggk
        ......kggggkggkggggkkggggk
        .......kkgggkggkggkkgkggk.
        .........kkkkkkkkkkkkkkk..
        """)

    static let pugBodySit2 = Layer(x: 11, y: 14, """
        ................kkkkk....
        ...............kgggggk...
        ..............kgggggggk..
        .............kgggggggggk.
        ............kgggggggggggk
        ...........kggggggggggggk
        ..........kgggggggggggggk
        ...kkk..kkggggggggggggggk
        ..kgggkkggggggggggggggggk
        .kgddkggggggggggggggggggk
        kgdgkgggggggggggggggggggk
        kgdgkgggggggggggggggggggk
        kggkggggggggddkggkggkggkk
        .kgkgggggggggkggggkkggggk
        ..kkgggggggggkggggkkggggk
        ...kgggggggggkggggkkggggk
        ...kgggggggggkggggkkggggk
        ....kgggggggkkggggkkggggk
        ....kggggggkgkggggkkggggk
        .....kggggkggkggggkkggggk
        ......kkgggkggkggkkgkggk.
        ........kkkkkkkkkkkkkkk..
        """)

    static let pugBodySleep0 = Layer(x: 12, y: 19, """
        ...kkk..................................
        ..kgggk.................................
        .kgddggk................................
        kgdggdggk...............................
        kgdgddggkkkkkkkkkkkkk...................
        kgggggggkggggggggggggkkk................
        .kgddggkggggggggggggggggk...............
        ..kgggkggggggggggggggggggk..............
        .kgkkkggggggggggggggggggggk.............
        .kgggggdddddggggggggggggggk.............
        .kgggddgggggddggggggggggggk.............
        .kgggdgggggggdggggggggggggk.............
        .kggdgggggggggdkkkkkkkkgggkkkkkkkkkkkk..
        ..kgdgggggggggkggggggggkgkggggggggggggk.
        ...kdggggggggkggggggggggkggggggggggggggk
        ....kkkdddddddkggggggggk.kggggggggggggk.
        .......kkkkkkkkkkkkkkkk...kkkkkkkkkkkk..
        """)

    static let pugBodySleep1 = Layer(x: 12, y: 18, """
        ...kkk..................................
        ..kgggk.................................
        .kgddggk................................
        kgdggdggk...............................
        kgdgddggkkkkkkkkkkkkk...................
        kgggggggkggggggggggggkkk................
        .kgddggkggggggggggggggggk...............
        ..kgggkggggggggggggggggggk..............
        .kgkkkggggggggggggggggggggk.............
        .kggggggggggggggggggggggggk.............
        .kgggggdddddggggggggggggggk.............
        .kgggddgggggddggggggggggggk.............
        .kgggdgggggggdggggggggggggk.............
        .kggdgggggggggdkkkkkkkkgggkkkkkkkkkkkk..
        ..kgdgggggggggkggggggggkgkggggggggggggk.
        ...kdggggggggkggggggggggkggggggggggggggk
        ....kkkdddddddkggggggggk.kggggggggggggk.
        .......kkkkkkkkkkkkkkkk...kkkkkkkkkkkk..
        """)

    static let pugBodyHeld0 = Layer(x: 19, y: 15, """
        .........kkkkk.........
        ......kkkgggggkkk......
        .....kgggggggggggk.....
        ....kgggggggggggggk....
        ...kkgggggggggggggkk...
        ..kgkgggggggggggggkgk..
        .kgggkgggggggggggkgggk.
        kgggggkgggggggggkgggggk
        kgggggkgggggggggkgggggk
        kgggggkgggggggggkgggggk
        kgggggkgggggggggkgggggk
        kgggggkkgggggggkkgggggk
        .kgggkggkgggggkggkgggk.
        ..kgkggggkgggkggggkgk..
        ...kgggggkgggkgggggk...
        ...kgggggkkkkkgggggk...
        ...kgggggk...kgggggk...
        ...kgggggk...kgggggk...
        ....kgggk.....kgggk....
        .....kgk.......kgk.....
        ......k.........k......
        """)

    static let pugHeads: [String: Layer] = [
        "open": pugHeadOpen,
        "closed": pugHeadClosed,
        "happy": pugHeadHappy,
        "pant": pugHeadPant,
        "tilt": pugHeadTilt,
    ]

    static let pugFrames: [String: [Frame]] = [
        "walk": [
            Frame(body: pugBodyWalk0, head: "open", headX: 39, headY: 9, showsNeck: true),
            Frame(body: pugBodyWalk1, head: "open", headX: 39, headY: 8, showsNeck: true),
            Frame(body: pugBodyWalk2, head: "open", headX: 39, headY: 9, showsNeck: true),
            Frame(body: pugBodyWalk3, head: "open", headX: 39, headY: 8, showsNeck: true),
        ],
        "run": [
            Frame(body: pugBodyWalk0, head: "pant", headX: 39, headY: 9, showsNeck: true),
            Frame(body: pugBodyWalk1, head: "pant", headX: 39, headY: 8, showsNeck: true),
            Frame(body: pugBodyWalk2, head: "pant", headX: 39, headY: 9, showsNeck: true),
            Frame(body: pugBodyWalk3, head: "pant", headX: 39, headY: 8, showsNeck: true),
        ],
        "sit": [
            Frame(body: pugBodySit0, head: "open", headX: 30, headY: 7, showsNeck: true),
            Frame(body: pugBodySit1, head: "open", headX: 30, headY: 7, showsNeck: true),
            Frame(body: pugBodySit2, head: "open", headX: 30, headY: 7, showsNeck: true),
            Frame(body: pugBodySit1, head: "open", headX: 30, headY: 7, showsNeck: true),
        ],
        "pant": [
            Frame(body: pugBodySit0, head: "tilt", headX: 30, headY: 7, showsNeck: true),
            Frame(body: pugBodySit1, head: "tilt", headX: 30, headY: 7, showsNeck: true),
            Frame(body: pugBodySit2, head: "tilt", headX: 30, headY: 7, showsNeck: true),
            Frame(body: pugBodySit1, head: "tilt", headX: 30, headY: 7, showsNeck: true),
        ],
        "blink": [
            Frame(body: pugBodySit1, head: "closed", headX: 30, headY: 7, showsNeck: true),
        ],
        "happy": [
            Frame(body: pugBodySit0, head: "happy", headX: 30, headY: 7, showsNeck: true),
            Frame(body: pugBodySit1, head: "happy", headX: 30, headY: 7, showsNeck: true),
            Frame(body: pugBodySit2, head: "happy", headX: 30, headY: 7, showsNeck: true),
            Frame(body: pugBodySit1, head: "happy", headX: 30, headY: 7, showsNeck: true),
        ],
        "sleep": [
            Frame(body: pugBodySleep0, head: "closed", headX: 36, headY: 16, showsNeck: false),
            Frame(body: pugBodySleep1, head: "closed", headX: 36, headY: 16, showsNeck: false),
        ],
        "held": [
            Frame(body: pugBodyHeld0, head: "open", headX: 30, headY: 4, showsNeck: true),
        ],
    ]

    static let pugPalette: Palette = [
        "k": 0x4A3A36,
        "g": 0xF0D9B5,
        "d": 0xD6B78C,
        "b": 0x15110F,
        "i": 0x15110F,
        "u": 0x4A2C1E,
        "h": 0xFFFFFF,
        "p": 0xFF9AA5,
        "o": 0xE8707F,
        "m": 0x4C403D,
        "c": 0x8E5BC7,
        "y": 0xFFD45A,
        "v": 0x8DA046,
        "V": 0x687A2C,
        "r": 0xE2383F,
        "R": 0xFFE3DA,
    ]

    static let cowboyHat0 = Layer(x: -13, y: -9, """
        .........kkk...kkk.........
        ........kPPPkkkPPPk........
        .......kPPPPPSPPPPPk.......
        .......kLPPPSSSPPPLk.......
        .......kLPPSSSSSPPLk.......
        ......kPPPPPSSSPPPPPk......
        ......kPPPPPSPSPPPPPk......
        .kk...kPPPPPPPPPPPPPk...kk.
        kLLk..kDDLDDDLDDDLDDk..kLLk
        kLLLkkkDDDDDDDDDDDDDkkkLLLk
        .kLLLPPPPPPPPPPPPPPPPPLLLk.
        ..kkPPPPPPPPPPPPPPPPPPPkk..
        ....kkkkDDDDDDDDDDDkkkk....
        ........kkkkkkkkkkk........
        """)

    static let cowboyPalette: Palette = [
        "k": 0x5A1E3E,
        "P": 0xF274B0,
        "L": 0xFFA9D2,
        "D": 0xC2437F,
        "S": 0x5A1E3E,
    ]

    static let pirateHat0 = Layer(x: -13, y: -8, """
        ..........kkkkkkk..........
        .......kkkBBBBBBBkkk.......
        .....kkBBBBBBBBBBBBBkk.....
        ....kBBBWWBBBBBBBWWBBBk....
        ...kBBBBWWWBBBBBWWWBBBBk...
        ..kBBBBBBWWWWWWWWWBBBBBBk..
        .kBBBBBBWWWBBBBBWWWBBBBBBk.
        kYBBBBBBWWBBBBBBBWWBBBBBBYk
        kYYBBBBBBBBBBBBBBBBBBBBBYYk
        .kYYYBBBBBBBBBBBBBBBBBYYYk.
        ..kkYYYYBBBBBBBBBBBYYYYkk..
        ....kkkYYYYYYYYYYYYYkkk....
        .......kkkkkkkkkkkkk.......
        """)

    static let piratePalette: Palette = [
        "k": 0x15141C,
        "B": 0x35323F,
        "W": 0xFFF6E6,
        "Y": 0xF2BC45,
    ]

    static let detectiveHat0 = Layer(x: -13, y: -8, """
        ...........kkkkk...........
        .......kkkkRRRRRkkkk.......
        .....kkTTCkRRkRRkCTTkk.....
        ....kTTTTCTkkkkkTCTTTTk....
        ...kCCCCCCCCCCCCCCCCCCCk...
        ...kTTCTTTCTTTTTCTTTCTTk...
        ..kTTTCTTTCTTTTTCTTTCTTTk..
        ..kTTTCTTTCTTTTTCTTTCTTTk..
        ..kCCCCCCCCCCCCCCCCCCCCCk..
        ..kkkkkkkkkkkkkkkkkkkkkkk..
        .kDDDDDDDDDDDDDDDDDDDDDDDk.
        kDDkkkkkkkkkkkkkkkkkkkkkDDk
        .kk.....................kk.
        """)

    static let detectivePalette: Palette = [
        "k": 0x4A3424,
        "T": 0xB98E5E,
        "C": 0x8A6038,
        "D": 0x9C7346,
        "R": 0xD8434E,
    ]

    static let vikingHat0 = Layer(x: -13, y: -7, """
        .kk.....................kk.
        kIIk...................kIIk
        kIIk...................kIIk
        kIIIk....kkkkkkkkk....kIIIk
        .kIIIkkkkMMMMGMMMMkkkkIIIk.
        .kIIIIIkMMLMMGMMLMMkIIIIIk.
        ..kkIIkMMLMMMGMMMLMMkIIkk..
        ....kkkMMMMMMGMMMMMMkkk....
        ......kMMMMMMGMMMMMMk......
        .....kGGGGGGGGGGGGGGGk.....
        .....kGNGGNGGNGGNGGNGk.....
        .....kkkkkkkkkkkkkkkkk.....
        """)

    static let vikingPalette: Palette = [
        "k": 0x3A3540,
        "I": 0xFFF3DA,
        "M": 0xA3AEBE,
        "L": 0xDCE4EE,
        "G": 0xE0A63C,
        "N": 0xFFE08A,
    ]

    static let propellerHat0 = Layer(x: -8, y: -9, """
        ..kkkkk...kkkkk..
        .kAAAAAkkkAAAAAk.
        ..kkkkk.k.kkkkk..
        ........k........
        .....kkkkkkk.....
        ...kkRRYYGBBkk...
        ..kRRRYYYGGBBBk..
        .kRRRRYYYGGBBBBk.
        .kRRRYYYYGGGBBBk.
        kRRRRYYYYGGGBBBBk
        kRRRRYYYYGGGBBBBk
        kkkkkkkkkkkkkkkkk
        kWWWWWWWWWWWWWWWk
        .kkkkkkkkkkkkkkk.
        """)

    static let propellerHat1 = Layer(x: -8, y: -9, """
        ......kkkkk......
        .....kAAAAAk.....
        ......kkkkk......
        ........k........
        .....kkkkkkk.....
        ...kkRRYYGBBkk...
        ..kRRRYYYGGBBBk..
        .kRRRRYYYGGBBBBk.
        .kRRRYYYYGGGBBBk.
        kRRRRYYYYGGGBBBBk
        kRRRRYYYYGGGBBBBk
        kkkkkkkkkkkkkkkkk
        kWWWWWWWWWWWWWWWk
        .kkkkkkkkkkkkkkk.
        """)

    static let propellerPalette: Palette = [
        "k": 0x2E3350,
        "R": 0xEF5350,
        "Y": 0xFFCB3D,
        "B": 0x4C8DF0,
        "G": 0x55C27A,
        "W": 0xFFFFFF,
        "A": 0xFF8A3D,
    ]

    static let hotdogHat0 = Layer(x: -13, y: -8, """
        ......kkkkkkkkkkkkkkk......
        ...kkkSSSSSSSSSSSSSSSkkk...
        ..kSSSSMMSSSSMMSSSSMMSSSk..
        .kSSSSMSSMSSMSSMSSMSSMSSSk.
        kSSSMMSSSSMMSSSSMMSSSSMMSSk
        kTSSSSSSSSSSSSSSSSSSSSSSSTk
        kUkkkkkkkkkkkkkkkkkkkkkkkUk
        .kBBLLBBBBBBBBBBBBBBBBBBBk.
        .kBBBBBBBBBBBBBBBBBBBBBBBk.
        ..kkDDDDDDDDDDDDDDDDDDDkk..
        ....kkkkkkkkkkkkkkkkkkk....
        """)

    static let hotdogPalette: Palette = [
        "k": 0x6B3420,
        "S": 0xD9563A,
        "T": 0xB8432C,
        "U": 0xB8432C,
        "M": 0xFFD23F,
        "B": 0xF2B566,
        "L": 0xFFDFA6,
        "D": 0xD8924A,
    ]

    static let mushroomHat0 = Layer(x: -12, y: -7, """
        .........kkkkkkk.........
        ......kkkRRRRRRRkkk......
        ....kkRRRRRWWWRRRRRkk....
        ...kRWWRRRWWWWWRRRWWRk...
        ..kRWWWWRRWWWWWRRWWWWRk..
        .kRRWWWWRRRWWWRRRWWWWRRk.
        .kRRRWWRRRRRRRRRRRWWRRRk.
        kRRRRRRRRRRRRRRRRRRRRRRRk
        kWWRRRRWWRRRRRRRWWRRRRWWk
        kDWWRRDWWWRRDRRWWWDRRWWDk
        .kDDDDDDDDDDDDDDDDDDDDDk.
        ..kkkkkkkkkkkkkkkkkkkkk..
        """)

    static let mushroomPalette: Palette = [
        "k": 0x6A1820,
        "R": 0xE5404A,
        "W": 0xFFF4EA,
        "D": 0xB92B38,
    ]

    static let duckHat0 = Layer(x: -8, y: -11, """
        ........kkkkk....
        .......kYYYYYk...
        ......kYYYYYYYk..
        ......kYYYYhbYkkk
        ......kYYYYbbYOOk
        .k....kYYYYYYOOk.
        kYk...kYYYYYYYk..
        kYYkkkkYYYYYYk...
        kYYYYYYYYYYYYYk..
        kYYYDDDDDYYYYYYk.
        .kYYYDDDYYYYYYYk.
        .kDYYYYYYYYYYYDk.
        ..kkDDDDDDDDDkk..
        ....kkkkkkkkk....
        """)

    static let duckPalette: Palette = [
        "k": 0x8A5A12,
        "Y": 0xFFD83D,
        "D": 0xF0B429,
        "O": 0xFF8A2B,
        "b": 0x2B2320,
        "h": 0xFFFFFF,
    ]

    static let strawHat0 = Layer(x: -13, y: -5, """
        ......kkkkkkkkkkkkkkk......
        .....kSSTSSSTSTSSSTSSk.....
        .....kTSSSTSSSSSTSSSTk.....
        .....kSSTSSSTSTnnnnnnk.....
        .....kvvvvvvvvnvnvnvvn.....
        .....kvvvvvvvvnvnvnvvn.....
        ...kkkVVVVVVVVnVnVnVVnkk...
        ..kSSSTTTTTTTTTnnnnnnSSSk..
        .kSTTSSSSTSSSTSSSTSSSSTTSk.
        kSTSSkkkkkkkkkkkkkkkkkSSTSk
        kSSkk.................kkSSk
        .kk.....................kk.
        """)

    static let strawPalette: Palette = [
        "k": 0x7A5426,
        "S": 0xF2D08A,
        "T": 0xD9AC5C,
        "v": 0x8DA046,
        "V": 0x687A2C,
        "n": 0x46541C,
    ]

    static let dogs: [Dog] = [
        Dog(id: "dachshund", name: "Dachshund", palette: dachshundPalette, heads: dachshundHeads,
            necks: [.collar: dachshundCollar, .bandana: dachshundBandana, .ribbon: dachshundRibbon],
            straps: dachshundStraps, hatY: -2, frames: dachshundFrames),
        Dog(id: "cream", name: "Cream Dachshund", palette: creamPalette, heads: creamHeads,
            necks: [.collar: creamCollar, .bandana: creamBandana, .ribbon: creamRibbon],
            straps: creamStraps, hatY: -2, frames: creamFrames),
        Dog(id: "husky", name: "Husky", palette: huskyPalette, heads: huskyHeads,
            necks: [.collar: huskyCollar, .bandana: huskyBandana, .ribbon: huskyRibbon],
            straps: huskyStraps, hatY: 4, frames: huskyFrames),
        Dog(id: "akita", name: "Akita", palette: akitaPalette, heads: akitaHeads,
            necks: [.collar: akitaCollar, .bandana: akitaBandana, .ribbon: akitaRibbon],
            straps: akitaStraps, hatY: 2, frames: akitaFrames),
        Dog(id: "pug", name: "Pug", palette: pugPalette, heads: pugHeads,
            necks: [.collar: pugCollar, .bandana: pugBandana, .ribbon: pugRibbon],
            straps: pugStraps, hatY: 0, frames: pugFrames),
    ]

    static let hats: [Hat] = [
        Hat(id: "none", name: "None", layers: [], palette: [:], neck: .collar, hidesEars: false),
        Hat(id: "cowboy", name: "Cowboy", layers: [cowboyHat0], palette: cowboyPalette,
            neck: .bandana, hidesEars: true),
        Hat(id: "pirate", name: "Pirate", layers: [pirateHat0], palette: piratePalette,
            neck: .collar, hidesEars: true),
        Hat(id: "detective", name: "Detective", layers: [detectiveHat0], palette: detectivePalette,
            neck: .collar, hidesEars: true),
        Hat(id: "viking", name: "Viking", layers: [vikingHat0], palette: vikingPalette,
            neck: .collar, hidesEars: true),
        Hat(id: "propeller", name: "Propeller", layers: [propellerHat0, propellerHat1], palette: propellerPalette,
            neck: .collar, hidesEars: true),
        Hat(id: "hotdog", name: "Hot Dog", layers: [hotdogHat0], palette: hotdogPalette,
            neck: .collar, hidesEars: true),
        Hat(id: "mushroom", name: "Mushroom", layers: [mushroomHat0], palette: mushroomPalette,
            neck: .collar, hidesEars: true),
        Hat(id: "duck", name: "Rubber Duck", layers: [duckHat0], palette: duckPalette,
            neck: .collar, hidesEars: false),
        Hat(id: "straw", name: "Straw", layers: [strawHat0], palette: strawPalette,
            neck: .ribbon, hidesEars: true),
    ]
}

MainActor.assumeIsolated {
    let app = NSApplication.shared
    app.setActivationPolicy(.accessory)
    let pet = Pet()
    let statusItem = NSStatusBar.system.statusItem(withLength: NSStatusItem.variableLength)
    statusItem.button?.title = "🐕"
    statusItem.menu = pet.menu
    withExtendedLifetime((pet, statusItem)) {
        app.run()
    }
}
