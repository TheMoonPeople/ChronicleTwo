// The on-screen gamepad of iOS, TheMoonPeople/Chronicle's Android overlay (ChronicleTouchOverlay.java) in UIKit: a
// view over the game's that draws the controls and takes every touch, so no draw call enters the game's frame. Its
// state reaches pad 0 through IosSetTouchOverlay.
//
// Two buttons at the top open the quick panel (gear: field of view, 3D resolution, camera distance and the touch
// options, all live) and the layout editor (sliders: drag controls to move them, pinch to resize them, Done keeps
// the layout in UserDefaults). Two combination buttons press several pad buttons at once: GUN (L1 + Cross) and
// PICK UP (R1 + Cross). A swipe on the right half of the screen turns the camera as a mouse does, and the left stick
// can float to wherever a thumb lands on the left half.

import ChronicleBridge
import UIKit

// Sixteen buttons, the left and the right stick, then the combination buttons.
private let buttons = 16
private let leftStick = 16
private let rightStick = 17
private let gunButton = 18
private let pickUpButton = 19
private let controls = 20

// Captures that press no control: a touch on nothing, and a swipe that turns the camera.
private let noControl = -1
private let swipeLook = -2

private let labels = ["↑", "↓", "←", "→", "×", "○", "□", "△", "L1", "R1", "L2", "R2", "SELECT", "START", "L3", "R3",
                      "", "", "GUN", "PICK UP"]

// Stable names for the saved layout, so a later change to the control order keeps what was saved.
private let names = ["up", "down", "left", "right", "cross", "circle", "square", "triangle", "l1", "r1", "l2", "r2",
                     "select", "start", "l3", "r3", "left_stick", "right_stick", "gun", "pick_up"]

// What the toolbar calls the selected control.
private let titles = ["D-pad Up", "D-pad Down", "D-pad Left", "D-pad Right", "Cross", "Circle", "Square", "Triangle",
                      "L1", "R1", "L2", "R2", "Select", "Start", "L3", "R3", "Left stick", "Right stick",
                      "Gun (L1+×)", "Pick up (R1+×)"]

private let labelColours: [UInt32] = [
    0xedf2ff, 0xedf2ff, 0xedf2ff, 0xedf2ff, 0x73b8ff, 0xff878b, 0xefa1e9, 0x8be7a5,
    0xedf2ff, 0xedf2ff, 0xedf2ff, 0xedf2ff, 0xedf2ff, 0xedf2ff, 0xedf2ff, 0xedf2ff,
    0xedf2ff, 0xedf2ff, 0xffb35c, 0x9be38f,
]

private let buttonBits: [UInt16] = (0..<buttons).map { IosButtonBit(Int32($0)) }

// The pad buttons each control presses: one for the ordinary buttons, several for a combination.
private let controlBits: [UInt16] = (0..<controls).map { control in
    switch control {
    case gunButton: return buttonBits[8] | buttonBits[4] // L1 + Cross
    case pickUpButton: return buttonBits[9] | buttonBits[4] // R1 + Cross
    case leftStick, rightStick: return 0
    default: return buttonBits[control]
    }
}

// A combination presses its shoulder button first and adds Cross this many game frames (60 a second) later, so
// the game sees L1 or R1 already held when Cross goes down.
private let comboLeadFrames = 3
private let comboLead: CFTimeInterval = Double(comboLeadFrames) / 60

// What a combination presses during its lead: the shoulder button alone.
private let comboLeadBits: [UInt16] = (0..<controls).map { control in
    switch control {
    case gunButton: return buttonBits[8] // L1
    case pickUpButton: return buttonBits[9] // R1
    default: return controlBits[control]
    }
}

private func isCombo(_ control: Int) -> Bool { control == gunButton || control == pickUpButton }

private func isStick(_ control: Int) -> Bool { control == leftStick || control == rightStick }

private let minControlScale: CGFloat = 0.5
private let maxControlScale: CGFloat = 2.5
private let minOverallScale: CGFloat = 0.6
private let maxOverallScale: CGFloat = 1.8
private let minOpacity: CGFloat = 0.15

// The layout editor's grid: off (free placement), fine or coarse, in points. While it is on, a dragged control
// also lines up with another control's centre within half a step, and a guide shows the line.
private let gridSteps: [CGFloat] = [0, 12, 24]
private let gridNames = ["Off", "Fine", "Coarse"]

// The quick panel's ranges. The field of view is the game's 52 degrees unless set; 3D resolution steps through
// the same presets as APP SETTINGS, Auto first.
private let retailFieldOfView: Float = 52
private let renderScalePresets: [Float] = [0, 0.75, 1, 1.25, 1.5, 1.75, 2, 2.5, 3]
// The frame rate slider's steps; 60 is stored as 0 (uncapped: the game's own 60 ticks).
private let frameRatePresets: [Float] = [30, 40, 45, 60]
// What Battery saver switches to: 720p 3D at 30 frames a second.
private let saverRenderScale: Float = 1.5
private let saverFrameCap: Float = 30

private func colour(_ argb: UInt32) -> UIColor {
    UIColor(red: CGFloat((argb >> 16) & 0xff) / 255, green: CGFloat((argb >> 8) & 0xff) / 255,
            blue: CGFloat(argb & 0xff) / 255, alpha: CGFloat((argb >> 24) & 0xff) / 255)
}

private func clamp(_ value: CGFloat, _ low: CGFloat, _ high: CGFloat) -> CGFloat { max(low, min(high, value)) }

private func same(_ a: IosTouchState, _ b: IosTouchState) -> Bool {
    a.buttons == b.buttons && a.left_x == b.left_x && a.left_y == b.left_y && a.right_x == b.right_x &&
        a.right_y == b.right_y
}

// One control's changes from the default layout. A position is a fraction of the safe area, so a layout made on
// one screen fits another; nil keeps the default. A toggle control latches: one tap holds it, the next lets go.
private struct ControlLayout: Codable, Equatable {
    var x: Double?
    var y: Double?
    var scale: Double?
    var hidden: Bool?
    var toggle: Bool?
}

private struct OverlayLayout: Codable, Equatable {
    var controls: [String: ControlLayout] = [:]
    var scale: Double?
    var opacity: Double?

    private static let key = "touch_overlay.layout.v1"

    static func load() -> OverlayLayout {
        guard let data = UserDefaults.standard.data(forKey: key),
              let layout = try? JSONDecoder().decode(OverlayLayout.self, from: data)
        else { return OverlayLayout() }
        return layout
    }

    func save() {
        if let data = try? JSONEncoder().encode(self) {
            UserDefaults.standard.set(data, forKey: Self.key)
        }
    }
}

// The touch options of the quick panel, kept apart from the layout so Reset leaves them alone.
private struct OverlayPrefs: Codable, Equatable {
    var swipeLook: Bool?
    var swipeSensitivity: Double? // Degrees of turn per point of swipe.
    var floatingStick: Bool?
    var haptics: Bool?
    var grid: Int?
    var batterySaver: Bool?
    var savedRenderScale: Float? // What Battery saver restores when it is switched off.
    var savedFrameCap: Float?
    var fsr: Bool?
    var sharpness: Float?

    var gridMode: Int { min(max(grid ?? 0, 0), gridSteps.count - 1) }
    var swipeOn: Bool { swipeLook ?? true }
    var sensitivity: Double { swipeSensitivity ?? 0.3 }
    var floatingOn: Bool { floatingStick ?? false }
    var hapticsOn: Bool { haptics ?? true }
    var fsrOn: Bool { fsr ?? true }
    var sharpnessValue: Float { sharpness ?? 0.5 }

    private static let key = "touch_overlay.prefs.v1"

    static func load() -> OverlayPrefs {
        guard let data = UserDefaults.standard.data(forKey: key),
              let prefs = try? JSONDecoder().decode(OverlayPrefs.self, from: data)
        else { return OverlayPrefs() }
        return prefs
    }

    func save() {
        if let data = try? JSONEncoder().encode(self) {
            UserDefaults.standard.set(data, forKey: Self.key)
        }
    }
}

// What a touch is doing: the control it went down on (or noControl, or swipeLook), when, where a floating stick
// was centred, and where a swipe was last read.
private struct Capture {
    let touch: UITouch
    let control: Int
    let began: CFTimeInterval
    var origin: CGPoint?
    var last: CGPoint
}

final class TouchOverlayView: UIView {
    private var cx = [CGFloat](repeating: 0, count: controls)
    private var cy = [CGFloat](repeating: 0, count: controls)
    private var radius = [CGFloat](repeating: 0, count: controls)
    private var controlHidden = [Bool](repeating: false, count: controls)
    // The default layout for the current safe area, before the saved changes.
    private var defaultX = [CGFloat](repeating: 0, count: controls)
    private var defaultY = [CGFloat](repeating: 0, count: controls)
    private var defaultRadius = [CGFloat](repeating: 0, count: controls)
    private var area = CGRect.zero

    // Each touch keeps the control it went down on, as on Android: a finger that slides off a button lets go of
    // it, and one that went down on nothing presses nothing.
    private var captures: [ObjectIdentifier: Capture] = [:]
    private var latched = Set<Int>()
    private var last = IosTouchState()
    private var pressed = Set<Int>()

    private var layout = OverlayLayout.load()
    private var prefs = OverlayPrefs.load()
    private let haptic = UIImpactFeedbackGenerator(style: .light)

    // Editing.
    private var editing = false
    private var layoutBeforeEditing = OverlayLayout()
    private var selected: Int?
    private var drags: [ObjectIdentifier: (touch: UITouch, control: Int, offset: CGPoint)] = [:]
    private var pinchStartScale: CGFloat = 1
    private var barPosition = 0 // 0 centre, 1 top, 2 bottom
    private let editButton = UIButton(type: .system)
    private let toolbar = UIView()
    private let status = UILabel()
    private var hideButton: UIButton?
    private var toggleButton: UIButton?
    private var gridButton: UIButton?
    private var guideX: CGFloat?
    private var guideY: CGFloat?
    private lazy var pinch = UIPinchGestureRecognizer(target: self, action: #selector(pinched(_:)))

    // The quick panel.
    private let panelButton = UIButton(type: .system)
    private let panel = UIView()
    private var panelOpen = false
    private let fovLabel = UILabel()
    private let fovSlider = UISlider()
    private let resolutionLabel = UILabel()
    private let resolutionSlider = UISlider()
    private let distanceLabel = UILabel()
    private let distanceSlider = UISlider()
    private let swipeLabel = UILabel()
    private let swipeSlider = UISlider()
    private let frameRateLabel = UILabel()
    private let frameRateSlider = UISlider()
    private let saverSwitch = UISwitch()
    private let fsrSwitch = UISwitch()
    private let sharpnessLabel = UILabel()
    private let sharpnessSlider = UISlider()
    private let swipeSwitch = UISwitch()
    private let floatingSwitch = UISwitch()
    private let hapticsSwitch = UISwitch()

    override init(frame: CGRect) {
        super.init(frame: frame)
        isOpaque = false
        backgroundColor = .clear
        isMultipleTouchEnabled = true
        contentMode = .redraw
        autoresizingMask = [.flexibleWidth, .flexibleHeight]
        pinch.isEnabled = false
        addGestureRecognizer(pinch)
        buildTopButtons()
        buildToolbar()
        buildPanel()
        applyOpacity()
    }

    required init?(coder: NSCoder) { nil }

    // MARK: Layout

    // Android's layout, in the safe area so the island and the home indicator cover nothing. It is computed again
    // only when the safe area changes: subviews (the toolbar, the panel) also lay this view out.
    override func layoutSubviews() {
        super.layoutSubviews()
        let next = bounds.inset(by: safeAreaInsets)
        guard next.width > 0, next.height > 0 else { return }
        if next != area {
            area = next
            computeDefaults()
            applyLayout()
            captures.removeAll()
            drags.removeAll()
            publish()
        }
        placeTopButtons()
        placeToolbar()
        placePanel()
    }

    private func computeDefaults() {
        let x0 = area.origin.x, y0 = area.origin.y, w = area.size.width, h = area.size.height
        let s = min(w, h)
        let scale = min(w / 1280, h / 720)
        let r = 46 * scale, small = 44 * scale, step = 104 * scale
        let side = clamp(0.08 + 0.08 * s / w, 0.10, 0.16)
        let left = x0 + side * w, right = x0 + (1 - side) * w, row = y0 + h * 0.52
        for i in 0..<controls {
            defaultRadius[i] = i < 12 ? r : i < buttons ? small : isStick(i) ? 80 * scale : small
        }
        defaultX[0] = left; defaultX[1] = left
        defaultY[0] = row - step; defaultY[1] = row + step
        defaultX[2] = left - step; defaultX[3] = left + step
        defaultY[2] = row; defaultY[3] = row
        defaultX[4] = right; defaultX[7] = right
        defaultY[4] = row + step; defaultY[7] = row - step
        defaultX[5] = right + step; defaultX[6] = right - step
        defaultY[5] = row; defaultY[6] = row
        defaultX[8] = left; defaultX[10] = left
        defaultX[9] = right; defaultX[11] = right
        defaultY[8] = y0 + h * 0.22; defaultY[9] = defaultY[8]
        defaultY[10] = y0 + h * 0.08; defaultY[11] = defaultY[10]
        defaultX[12] = x0 + w * 0.43; defaultX[13] = x0 + w * 0.57
        defaultY[12] = y0 + h * 0.92; defaultY[13] = defaultY[12]
        defaultX[16] = x0 + (side + 0.025) * w; defaultX[17] = x0 + (1 - side - 0.025) * w
        defaultY[16] = y0 + h * 0.86; defaultY[17] = defaultY[16]
        // Android has no L3 or R3; here they sit beside their sticks, on the side facing the centre.
        defaultX[14] = defaultX[16] + defaultRadius[16] + small * 1.4
        defaultX[15] = defaultX[17] - defaultRadius[17] - small * 1.4
        defaultY[14] = defaultY[16]; defaultY[15] = defaultY[16]
        // The combinations sit inside the face buttons, clear of the square and of R1.
        defaultX[gunButton] = right - 2.1 * step
        defaultY[gunButton] = row - 1.1 * step
        defaultX[pickUpButton] = right - 2.1 * step
        defaultY[pickUpButton] = row + 1.1 * step
    }

    private func overallScale() -> CGFloat { CGFloat(layout.scale ?? 1) }

    private func controlScale(_ control: Int) -> CGFloat { CGFloat(layout.controls[names[control]]?.scale ?? 1) }

    private func isToggle(_ control: Int) -> Bool {
        !isStick(control) && (layout.controls[names[control]]?.toggle ?? false)
    }

    private func applyLayout() {
        guard area.width > 0 else { return }
        for i in 0..<controls {
            let saved = layout.controls[names[i]]
            cx[i] = saved?.x.map { area.minX + CGFloat($0) * area.width } ?? defaultX[i]
            cy[i] = saved?.y.map { area.minY + CGFloat($0) * area.height } ?? defaultY[i]
            radius[i] = defaultRadius[i] * controlScale(i) * overallScale()
            controlHidden[i] = saved?.hidden ?? false
        }
        latched = latched.filter { isToggle($0) && !controlHidden[$0] }
        setNeedsDisplay()
    }

    private func applyOpacity() {
        alpha = editing || panelOpen ? 1 : max(minOpacity, CGFloat(layout.opacity ?? 1))
    }

    private func update(_ control: Int, _ change: (inout ControlLayout) -> Void) {
        var saved = layout.controls[names[control]] ?? ControlLayout()
        change(&saved)
        layout.controls[names[control]] = saved
    }

    private func move(_ control: Int, to point: CGPoint) {
        var x = clamp(point.x, area.minX, area.maxX)
        var y = clamp(point.y, area.minY, area.maxY)
        guideX = nil
        guideY = nil
        let step = gridSteps[prefs.gridMode]
        if step > 0 {
            x = area.minX + ((x - area.minX) / step).rounded() * step
            y = area.minY + ((y - area.minY) / step).rounded() * step
            // Another control's centre wins over the grid, the nearest within half a step.
            var bestX = step / 2, bestY = step / 2
            for other in 0..<controls where other != control && !controlHidden[other] {
                let dx = abs(point.x - cx[other]), dy = abs(point.y - cy[other])
                if dx < bestX {
                    bestX = dx
                    x = cx[other]
                    guideX = x
                }
                if dy < bestY {
                    bestY = dy
                    y = cy[other]
                    guideY = y
                }
            }
            x = clamp(x, area.minX, area.maxX)
            y = clamp(y, area.minY, area.maxY)
        }
        update(control) {
            $0.x = Double((x - self.area.minX) / self.area.width)
            $0.y = Double((y - self.area.minY) / self.area.height)
        }
        cx[control] = x
        cy[control] = y
    }

    private func setScale(_ control: Int, _ scale: CGFloat) {
        let value = clamp(scale, minControlScale, maxControlScale)
        update(control) { $0.scale = Double(value) }
        radius[control] = defaultRadius[control] * value * overallScale()
    }

    // MARK: Input

    private func distance(_ control: Int, _ p: CGPoint) -> CGFloat { hypot(p.x - cx[control], p.y - cy[control]) }

    // The nearest control under the point, so overlapping controls stay reachable.
    private func hit(_ p: CGPoint, includeHidden: Bool) -> Int {
        var best = noControl
        var bestDistance = CGFloat.greatestFiniteMagnitude
        for i in 0..<controls where includeHidden || !controlHidden[i] {
            let d = distance(i, p)
            if d <= radius[i], d < bestDistance {
                best = i
                bestDistance = d
            }
        }
        return best
    }

    // Where the left stick is centred now: where a floating stick's thumb landed, or its place in the layout.
    private func stickCentre(_ control: Int) -> CGPoint {
        if control == leftStick, let origin = captures.values.first(where: { $0.control == leftStick })?.origin {
            return origin
        }
        return CGPoint(x: cx[control], y: cy[control])
    }

    private func publish() {
        var next = IosTouchState()
        var nextPressed = Set<Int>()
        if !isHidden && !editing {
            let now = CACurrentMediaTime()
            for capture in captures.values where capture.control >= 0 {
                let control = capture.control
                let p = capture.touch.location(in: self)
                if !isStick(control) {
                    if distance(control, p) <= radius[control] {
                        let leading = isCombo(control) && now - capture.began < comboLead
                        next.buttons |= leading ? comboLeadBits[control] : controlBits[control]
                        nextPressed.insert(control)
                    }
                    continue
                }
                let centre = capture.origin ?? CGPoint(x: cx[control], y: cy[control])
                var x = clamp((p.x - centre.x) / radius[control], -1, 1)
                var y = clamp((p.y - centre.y) / radius[control], -1, 1)
                let magnitude = hypot(x, y)
                if magnitude > 1 {
                    x /= magnitude
                    y /= magnitude
                }
                if control == leftStick {
                    next.left_x = Float(x)
                    next.left_y = Float(y)
                } else {
                    next.right_x = Float(x)
                    next.right_y = Float(y)
                }
            }
            for control in latched {
                next.buttons |= controlBits[control]
                nextPressed.insert(control)
            }
        }
        if !same(next, last) || nextPressed != pressed {
            last = next
            pressed = nextPressed
            setNeedsDisplay()
        }
        IosSetTouchOverlay(next)
    }

    private func tap() {
        if prefs.hapticsOn {
            haptic.impactOccurred()
        }
    }

    override func touchesBegan(_ touches: Set<UITouch>, with event: UIEvent?) {
        if editing {
            for touch in touches {
                let p = touch.location(in: self)
                let control = hit(p, includeHidden: true)
                if control >= 0 {
                    selected = control
                    drags[ObjectIdentifier(touch)] = (touch, control, CGPoint(x: cx[control] - p.x, y: cy[control] - p.y))
                }
            }
            refreshToolbar()
            setNeedsDisplay()
            return
        }
        let now = CACurrentMediaTime()
        var combo = false
        for touch in touches {
            let p = touch.location(in: self)
            var control = hit(p, includeHidden: false)
            var origin: CGPoint?
            if control >= 0 && isToggle(control) {
                // A latching control acts on the tap itself; holding it adds nothing.
                if latched.remove(control) == nil {
                    latched.insert(control)
                }
                tap()
                control = noControl
            } else if control >= 0 {
                if !isStick(control) {
                    tap()
                }
                combo = combo || isCombo(control)
            } else if prefs.floatingOn && p.x < area.midX && !captures.values.contains(where: { $0.control == leftStick }) {
                control = leftStick
                origin = p
            } else if prefs.swipeOn && p.x >= area.midX {
                control = swipeLook
            }
            captures[ObjectIdentifier(touch)] = Capture(touch: touch, control: control, began: now, origin: origin, last: p)
        }
        publish()
        if combo {
            // A held finger sends no more touch events, so a timer adds Cross once the lead has passed. The game
            // turns the main run loop between frames, which fires it.
            let timer = Timer(timeInterval: comboLead + 0.002, repeats: false) { [weak self] _ in
                MainActor.assumeIsolated { self?.publish() }
            }
            RunLoop.main.add(timer, forMode: .common)
        }
    }

    override func touchesMoved(_ touches: Set<UITouch>, with event: UIEvent?) {
        if editing {
            for (touch, control, offset) in drags.values {
                let p = touch.location(in: self)
                move(control, to: CGPoint(x: p.x + offset.x, y: p.y + offset.y))
            }
            setNeedsDisplay()
            return
        }
        // Swipe look: right turns right and up looks up, by the distance moved, as a mouse turns the camera.
        let radiansPerPoint = prefs.sensitivity * Double.pi / 180
        var yaw = 0.0
        var pitch = 0.0
        for touch in touches {
            let id = ObjectIdentifier(touch)
            guard var capture = captures[id], capture.control == swipeLook else { continue }
            let p = touch.location(in: self)
            yaw += Double(p.x - capture.last.x) * radiansPerPoint
            pitch -= Double(p.y - capture.last.y) * radiansPerPoint
            capture.last = p
            captures[id] = capture
        }
        if yaw != 0 || pitch != 0 {
            IosAddTouchLook(Float(yaw), Float(pitch))
        }
        publish()
    }

    override func touchesEnded(_ touches: Set<UITouch>, with event: UIEvent?) {
        for touch in touches {
            captures[ObjectIdentifier(touch)] = nil
            drags[ObjectIdentifier(touch)] = nil
        }
        if editing {
            if drags.isEmpty && (guideX != nil || guideY != nil) {
                guideX = nil
                guideY = nil
                setNeedsDisplay()
            }
        } else {
            publish()
        }
    }

    override func touchesCancelled(_ touches: Set<UITouch>, with event: UIEvent?) {
        touchesEnded(touches, with: event)
    }

    @objc private func pinched(_ gesture: UIPinchGestureRecognizer) {
        guard editing else { return }
        switch gesture.state {
        case .began:
            let control = hit(gesture.location(in: self), includeHidden: true)
            if control >= 0 {
                selected = control
            }
            drags.removeAll()
            if let control = selected {
                pinchStartScale = controlScale(control)
            }
            refreshToolbar()
        case .changed:
            if let control = selected {
                setScale(control, pinchStartScale * gesture.scale)
                refreshToolbar()
                setNeedsDisplay()
            }
        default:
            break
        }
    }

    func setControlsVisible(_ visible: Bool) {
        if isHidden == !visible {
            return
        }
        if !visible {
            if editing {
                finishEditing(save: true)
            }
            if panelOpen {
                setPanelOpen(false)
            }
        }
        isHidden = !visible
        if !visible {
            captures.removeAll()
            latched.removeAll()
        }
        publish()
    }

    // MARK: Top buttons

    private func configureTopButton(_ button: UIButton, _ symbol: String, _ label: String,
                                    _ action: @escaping (TouchOverlayView) -> Void) {
        var configuration = UIButton.Configuration.gray()
        configuration.image = UIImage(systemName: symbol)
        configuration.cornerStyle = .capsule
        configuration.baseForegroundColor = .white
        configuration.background.backgroundColor = UIColor(white: 0.15, alpha: 0.55)
        button.configuration = configuration
        button.accessibilityLabel = label
        button.addAction(UIAction { [weak self] _ in
            guard let self else { return }
            action(self)
        }, for: .touchUpInside)
        addSubview(button)
    }

    private func buildTopButtons() {
        configureTopButton(panelButton, "gearshape", "Quick settings") { view in view.setPanelOpen(!view.panelOpen) }
        configureTopButton(editButton, "slider.horizontal.3", "Edit touch controls") { view in view.startEditing() }
    }

    private func placeTopButtons() {
        let size: CGFloat = 36
        panelButton.frame = CGRect(x: area.midX - size - 4, y: area.minY + 4, width: size, height: size)
        editButton.frame = CGRect(x: area.midX + 4, y: area.minY + 4, width: size, height: size)
        panelButton.isHidden = editing
        editButton.isHidden = editing || panelOpen
    }

    // MARK: Editing

    private func toolButton(_ title: String, _ action: @escaping (TouchOverlayView) -> Void) -> UIButton {
        var configuration = UIButton.Configuration.gray()
        configuration.title = title
        configuration.buttonSize = .small
        configuration.cornerStyle = .medium
        configuration.baseForegroundColor = .white
        configuration.background.backgroundColor = UIColor(white: 0.28, alpha: 1)
        let button = UIButton(configuration: configuration)
        button.addAction(UIAction { [weak self] _ in
            guard let self else { return }
            action(self)
            self.refreshToolbar()
            self.setNeedsDisplay()
        }, for: .touchUpInside)
        return button
    }

    private func buildToolbar() {
        toolbar.backgroundColor = UIColor(white: 0.08, alpha: 0.88)
        toolbar.layer.cornerRadius = 14
        toolbar.isHidden = true

        status.textColor = .white
        status.font = .monospacedDigitSystemFont(ofSize: 13, weight: .medium)
        status.textAlignment = .center
        status.numberOfLines = 2

        let hide = toolButton("Hide") { view in
            guard let control = view.selected else { return }
            let now = !view.controlHidden[control]
            view.update(control) { $0.hidden = now }
            view.controlHidden[control] = now
        }
        hideButton = hide
        let toggle = toolButton("Toggle") { view in
            guard let control = view.selected, !isStick(control) else { return }
            let now = !view.isToggle(control)
            view.update(control) { $0.toggle = now }
        }
        toggleButton = toggle
        let grid = toolButton("Grid: Off") { view in
            view.prefs.grid = (view.prefs.gridMode + 1) % gridSteps.count
            view.prefs.save()
        }
        gridButton = grid

        let selectedRow = UIStackView(arrangedSubviews: [
            toolButton("Size −") { view in
                if let c = view.selected { view.setScale(c, view.controlScale(c) - 0.1) }
            },
            toolButton("Size +") { view in
                if let c = view.selected { view.setScale(c, view.controlScale(c) + 0.1) }
            },
            hide,
            toggle,
            toolButton("All −") { view in
                view.layout.scale = Double(clamp(view.overallScale() - 0.1, minOverallScale, maxOverallScale))
                view.applyLayout()
            },
            toolButton("All +") { view in
                view.layout.scale = Double(clamp(view.overallScale() + 0.1, minOverallScale, maxOverallScale))
                view.applyLayout()
            },
        ])
        let viewRow = UIStackView(arrangedSubviews: [
            toolButton("Fade −") { view in
                view.layout.opacity = Double(clamp(CGFloat(view.layout.opacity ?? 1) - 0.1, minOpacity, 1))
            },
            toolButton("Fade +") { view in
                view.layout.opacity = Double(clamp(CGFloat(view.layout.opacity ?? 1) + 0.1, minOpacity, 1))
            },
            toolButton("Reset") { view in
                view.layout = OverlayLayout()
                view.applyLayout()
            },
            toolButton("Move bar") { view in
                view.barPosition = (view.barPosition + 1) % 3
                view.placeToolbar()
            },
            grid,
            toolButton("Cancel") { view in view.finishEditing(save: false) },
            toolButton("Done") { view in view.finishEditing(save: true) },
        ])
        for row in [selectedRow, viewRow] {
            row.axis = .horizontal
            row.spacing = 6
            row.distribution = .fillEqually
        }
        let stack = UIStackView(arrangedSubviews: [status, selectedRow, viewRow])
        stack.axis = .vertical
        stack.spacing = 8
        stack.translatesAutoresizingMaskIntoConstraints = false
        toolbar.addSubview(stack)
        NSLayoutConstraint.activate([
            stack.leadingAnchor.constraint(equalTo: toolbar.leadingAnchor, constant: 10),
            stack.trailingAnchor.constraint(equalTo: toolbar.trailingAnchor, constant: -10),
            stack.topAnchor.constraint(equalTo: toolbar.topAnchor, constant: 8),
            stack.bottomAnchor.constraint(equalTo: toolbar.bottomAnchor, constant: -10),
        ])
        addSubview(toolbar)
    }

    private func fittedHeight(_ view: UIView, width: CGFloat) -> CGFloat {
        view.systemLayoutSizeFitting(
            CGSize(width: width, height: UIView.layoutFittingCompressedSize.height),
            withHorizontalFittingPriority: .required, verticalFittingPriority: .fittingSizeLevel).height
    }

    private func placeToolbar() {
        guard area.width > 0 else { return }
        let width = min(area.width - 16, 620)
        let height = fittedHeight(toolbar, width: width)
        let y: CGFloat
        switch barPosition {
        case 1: y = area.minY + 4
        case 2: y = area.maxY - height - 4
        default: y = area.midY - height / 2
        }
        toolbar.frame = CGRect(x: area.midX - width / 2, y: y, width: width, height: height)
    }

    private func refreshToolbar() {
        guard editing else { return }
        let overall = Int((overallScale() * 100).rounded())
        let opacity = Int((max(minOpacity, CGFloat(layout.opacity ?? 1)) * 100).rounded())
        if let control = selected {
            let size = Int((controlScale(control) * 100).rounded())
            let state = (controlHidden[control] ? " · hidden" : "") + (isToggle(control) ? " · toggle" : "")
            status.text = "\(titles[control]): size \(size)%\(state)\nAll \(overall)% · Opacity \(opacity)%"
        } else {
            status.text = "Drag a control to move it, pinch to resize it\nAll \(overall)% · Opacity \(opacity)%"
        }
        var hideConfiguration = hideButton?.configuration
        hideConfiguration?.title = selected.map { controlHidden[$0] ? "Show" : "Hide" } ?? "Hide"
        hideButton?.configuration = hideConfiguration
        hideButton?.isEnabled = selected != nil
        var toggleConfiguration = toggleButton?.configuration
        toggleConfiguration?.title = selected.map { isToggle($0) ? "Hold" : "Toggle" } ?? "Toggle"
        toggleButton?.configuration = toggleConfiguration
        toggleButton?.isEnabled = selected.map { !isStick($0) } ?? false
        var gridConfiguration = gridButton?.configuration
        gridConfiguration?.title = "Grid: \(gridNames[prefs.gridMode])"
        gridButton?.configuration = gridConfiguration
    }

    private func startEditing() {
        guard !editing else { return }
        if panelOpen {
            setPanelOpen(false)
        }
        editing = true
        layoutBeforeEditing = layout
        selected = nil
        captures.removeAll()
        latched.removeAll()
        drags.removeAll()
        pinch.isEnabled = true
        toolbar.isHidden = false
        placeTopButtons()
        applyOpacity()
        publish() // Releases every button the game still sees held.
        refreshToolbar()
        placeToolbar()
        setNeedsDisplay()
    }

    private func finishEditing(save: Bool) {
        guard editing else { return }
        editing = false
        if save {
            if layout != layoutBeforeEditing {
                layout.save()
            }
        } else {
            layout = layoutBeforeEditing
            applyLayout()
        }
        selected = nil
        drags.removeAll()
        pinch.isEnabled = false
        toolbar.isHidden = true
        placeTopButtons()
        applyOpacity()
        publish()
        setNeedsDisplay()
    }

    // MARK: Quick panel

    private func panelRow(_ label: UILabel, _ control: UIView) -> UIStackView {
        label.textColor = .white
        label.font = .monospacedDigitSystemFont(ofSize: 13, weight: .medium)
        label.adjustsFontSizeToFitWidth = true
        label.minimumScaleFactor = 0.7
        label.widthAnchor.constraint(equalToConstant: 170).isActive = true
        let row = UIStackView(arrangedSubviews: [label, control])
        row.axis = .horizontal
        row.spacing = 10
        row.alignment = .center
        return row
    }

    private func switchItem(_ title: String, _ toggle: UISwitch) -> UIStackView {
        let label = UILabel()
        label.text = title
        label.textColor = .white
        label.font = .systemFont(ofSize: 13, weight: .medium)
        let item = UIStackView(arrangedSubviews: [label, toggle])
        item.axis = .horizontal
        item.spacing = 6
        item.alignment = .center
        return item
    }

    private func buildPanel() {
        panel.backgroundColor = UIColor(white: 0.08, alpha: 0.9)
        panel.layer.cornerRadius = 14
        panel.isHidden = true

        fovSlider.minimumValue = 40
        fovSlider.maximumValue = 120
        resolutionSlider.minimumValue = 0
        resolutionSlider.maximumValue = Float(renderScalePresets.count - 1)
        distanceSlider.minimumValue = 50
        distanceSlider.maximumValue = 200
        swipeSlider.minimumValue = 0.05
        swipeSlider.maximumValue = 1.0
        frameRateSlider.minimumValue = 0
        frameRateSlider.maximumValue = Float(frameRatePresets.count - 1)
        sharpnessSlider.minimumValue = 0
        sharpnessSlider.maximumValue = 1
        for slider in [fovSlider, resolutionSlider, frameRateSlider, distanceSlider, swipeSlider, sharpnessSlider] {
            slider.minimumTrackTintColor = UIColor(red: 0.93, green: 0.74, blue: 0.36, alpha: 1)
            slider.addAction(UIAction { [weak self] action in
                guard let self, let slider = action.sender as? UISlider else { return }
                self.sliderChanged(slider)
            }, for: .valueChanged)
        }
        saverSwitch.onTintColor = UIColor(red: 0.45, green: 0.85, blue: 0.45, alpha: 1)
        saverSwitch.transform = CGAffineTransform(scaleX: 0.8, y: 0.8)
        saverSwitch.addAction(UIAction { [weak self] _ in self?.saverChanged() }, for: .valueChanged)
        for toggle in [swipeSwitch, floatingSwitch, hapticsSwitch, fsrSwitch] {
            toggle.onTintColor = UIColor(red: 0.93, green: 0.74, blue: 0.36, alpha: 1)
            toggle.transform = CGAffineTransform(scaleX: 0.8, y: 0.8)
            toggle.addAction(UIAction { [weak self] _ in self?.switchesChanged() }, for: .valueChanged)
        }

        // Each label before its own switch, in two rows so none is squeezed off the panel.
        let displaySwitches = UIStackView(arrangedSubviews: [
            switchItem("Battery saver", saverSwitch),
            switchItem("FSR", fsrSwitch),
        ])
        let controlSwitches = UIStackView(arrangedSubviews: [
            switchItem("Swipe camera", swipeSwitch),
            switchItem("Floating stick", floatingSwitch),
            switchItem("Haptics", hapticsSwitch),
        ])
        for row in [displaySwitches, controlSwitches] {
            row.axis = .horizontal
            row.distribution = .equalSpacing
        }

        var closeConfiguration = UIButton.Configuration.filled()
        closeConfiguration.title = "Done"
        closeConfiguration.buttonSize = .small
        closeConfiguration.baseBackgroundColor = UIColor(red: 0.93, green: 0.74, blue: 0.36, alpha: 1)
        closeConfiguration.baseForegroundColor = .black
        let close = UIButton(configuration: closeConfiguration)
        close.addAction(UIAction { [weak self] _ in self?.setPanelOpen(false) }, for: .touchUpInside)

        let stack = UIStackView(arrangedSubviews: [
            panelRow(fovLabel, fovSlider),
            panelRow(resolutionLabel, resolutionSlider),
            panelRow(sharpnessLabel, sharpnessSlider),
            panelRow(frameRateLabel, frameRateSlider),
            panelRow(distanceLabel, distanceSlider),
            panelRow(swipeLabel, swipeSlider),
            displaySwitches,
            controlSwitches,
            close,
        ])
        stack.axis = .vertical
        stack.spacing = 6
        stack.translatesAutoresizingMaskIntoConstraints = false
        panel.addSubview(stack)
        NSLayoutConstraint.activate([
            stack.leadingAnchor.constraint(equalTo: panel.leadingAnchor, constant: 14),
            stack.trailingAnchor.constraint(equalTo: panel.trailingAnchor, constant: -14),
            stack.topAnchor.constraint(equalTo: panel.topAnchor, constant: 10),
            stack.bottomAnchor.constraint(equalTo: panel.bottomAnchor, constant: -10),
        ])
        addSubview(panel)
        applyUpscaler()
    }

    private func placePanel() {
        guard area.width > 0 else { return }
        let width = min(area.width - 16, 480)
        let height = min(fittedHeight(panel, width: width), area.height - 8)
        // Under the top buttons, centred, so the controls at both sides stay usable while it is open; where the
        // screen is short it moves up as far as it must.
        let y = min(area.minY + 44, area.maxY - height - 4)
        panel.frame = CGRect(x: area.midX - width / 2, y: max(area.minY + 4, y), width: width, height: height)
    }

    private func setPanelOpen(_ open: Bool) {
        panelOpen = open
        panel.isHidden = !open
        if open {
            loadPanel()
            placePanel()
        }
        placeTopButtons()
        applyOpacity()
    }

    // The panel shows the live settings each time it opens: APP SETTINGS may have changed them meanwhile.
    private func loadPanel() {
        let fov = IosGetViewSetting(IosViewFieldOfView)
        fovSlider.value = fov > 0 ? fov : retailFieldOfView
        let scale = IosGetViewSetting(IosViewRenderScale)
        let index = renderScalePresets.enumerated().min { abs($0.element - scale) < abs($1.element - scale) }?.offset ?? 0
        resolutionSlider.value = Float(index)
        let cap = IosGetViewSetting(IosViewFrameCap)
        let fps = cap > 0 && cap < 60 ? cap : 60
        frameRateSlider.value = Float(frameRatePresets.enumerated().min { abs($0.element - fps) < abs($1.element - fps) }?.offset ?? 0)
        saverSwitch.isOn = prefs.batterySaver ?? false
        distanceSlider.value = IosGetViewSetting(IosViewCameraDistance) * 100
        swipeSlider.value = Float(prefs.sensitivity)
        swipeSwitch.isOn = prefs.swipeOn
        floatingSwitch.isOn = prefs.floatingOn
        hapticsSwitch.isOn = prefs.hapticsOn
        fsrSwitch.isOn = prefs.fsrOn
        sharpnessSlider.value = prefs.sharpnessValue
        refreshPanelLabels()
    }

    private func refreshPanelLabels() {
        let fov = Int(fovSlider.value.rounded())
        fovLabel.text = fov == Int(retailFieldOfView) ? "Field of view \(fov)° (orig.)" : "Field of view \(fov)°"
        let scale = renderScalePresets[Int(resolutionSlider.value.rounded())]
        resolutionLabel.text = scale == 0 ? "3D resolution Auto" : "3D resolution \(Int(480 * scale))p"
        let fps = Int(frameRatePresets[Int(frameRateSlider.value.rounded())])
        frameRateLabel.text = fps == 60 ? "Frame rate 60 fps (full)" : "Frame rate \(fps) fps"
        if let reason = HeatGovernor.shared.reason, fps > 30 {
            frameRateLabel.text = "Frame rate 30 fps (\(reason))"
        }
        distanceLabel.text = "Camera distance \(Int((distanceSlider.value / 5).rounded() * 5))%"
        swipeLabel.text = String(format: "Swipe speed %.2f°/pt", Double((swipeSlider.value * 20).rounded() / 20))
        swipeSlider.isEnabled = swipeSwitch.isOn
        let sharp = Int((sharpnessSlider.value * 10).rounded() * 10)
        sharpnessLabel.text = fsrSwitch.isOn ? (sharp == 0 ? "FSR sharpening off" : "FSR sharpening \(sharp)%") : "FSR off (smooth upscale)"
        sharpnessSlider.isEnabled = fsrSwitch.isOn
    }

    // Each slider snaps to its steps, and only a new step reaches the game: a render scale step recreates the
    // render targets, and every applied step saves config.json.
    private func sliderChanged(_ slider: UISlider) {
        switch slider {
        case fovSlider:
            let degrees = slider.value.rounded()
            _ = IosSetViewSetting(IosViewFieldOfView, degrees == retailFieldOfView ? 0 : degrees)
        case resolutionSlider:
            let index = Int(slider.value.rounded())
            _ = IosSetViewSetting(IosViewRenderScale, renderScalePresets[index])
            leaveSaver()
        case frameRateSlider:
            let fps = frameRatePresets[Int(slider.value.rounded())]
            _ = IosSetViewSetting(IosViewFrameCap, fps >= 60 ? 0 : fps)
            leaveSaver()
        case distanceSlider:
            let percent = (slider.value / 5).rounded() * 5
            _ = IosSetViewSetting(IosViewCameraDistance, percent / 100)
        case sharpnessSlider:
            prefs.sharpness = (slider.value * 10).rounded() / 10
            prefs.save()
            applyUpscaler()
        case swipeSlider:
            prefs.swipeSensitivity = Double((slider.value * 20).rounded() / 20)
            prefs.save()
        default:
            break
        }
        refreshPanelLabels()
    }

    func applyUpscaler() {
        IosSetUpscaler(prefs.fsrOn, prefs.sharpnessValue)
    }

    // Battery saver remembers the resolution and frame rate it replaces and puts them back when switched off.
    private func saverChanged() {
        if saverSwitch.isOn {
            prefs.savedRenderScale = IosGetViewSetting(IosViewRenderScale)
            prefs.savedFrameCap = IosGetViewSetting(IosViewFrameCap)
            _ = IosSetViewSetting(IosViewRenderScale, saverRenderScale)
            _ = IosSetViewSetting(IosViewFrameCap, saverFrameCap)
        } else {
            _ = IosSetViewSetting(IosViewRenderScale, prefs.savedRenderScale ?? 0)
            _ = IosSetViewSetting(IosViewFrameCap, prefs.savedFrameCap ?? 0)
        }
        prefs.batterySaver = saverSwitch.isOn
        prefs.save()
        loadPanel()
    }

    // Moving the resolution or frame rate by hand ends Battery saver; its values become the new ones.
    private func leaveSaver() {
        guard prefs.batterySaver == true else { return }
        prefs.batterySaver = false
        prefs.savedRenderScale = nil
        prefs.savedFrameCap = nil
        prefs.save()
        saverSwitch.setOn(false, animated: true)
    }

    private func switchesChanged() {
        prefs.swipeLook = swipeSwitch.isOn
        prefs.floatingStick = floatingSwitch.isOn
        prefs.haptics = hapticsSwitch.isOn
        prefs.fsr = fsrSwitch.isOn
        prefs.save()
        applyUpscaler()
        refreshPanelLabels()
    }

    // MARK: Drawing

    // The editor's grid, every fourth line stronger, and the guides of the current alignment.
    private func drawGrid(_ context: CGContext) {
        let step = gridSteps[prefs.gridMode]
        if step > 0 {
            var index = 0
            var x = area.minX
            while x <= area.maxX + 0.5 {
                context.setStrokeColor(UIColor(white: 1, alpha: index % 4 == 0 ? 0.16 : 0.07).cgColor)
                context.setLineWidth(1)
                context.strokeLineSegments(between: [CGPoint(x: x, y: area.minY), CGPoint(x: x, y: area.maxY)])
                x += step
                index += 1
            }
            index = 0
            var y = area.minY
            while y <= area.maxY + 0.5 {
                context.setStrokeColor(UIColor(white: 1, alpha: index % 4 == 0 ? 0.16 : 0.07).cgColor)
                context.setLineWidth(1)
                context.strokeLineSegments(between: [CGPoint(x: area.minX, y: y), CGPoint(x: area.maxX, y: y)])
                y += step
                index += 1
            }
        }
        context.setStrokeColor(UIColor.systemYellow.withAlphaComponent(0.8).cgColor)
        context.setLineWidth(1.5)
        if let x = guideX {
            context.strokeLineSegments(between: [CGPoint(x: x, y: area.minY), CGPoint(x: x, y: area.maxY)])
        }
        if let y = guideY {
            context.strokeLineSegments(between: [CGPoint(x: area.minX, y: y), CGPoint(x: area.maxX, y: y)])
        }
    }

    private func disc(_ context: CGContext, _ x: CGFloat, _ y: CGFloat, _ r: CGFloat, fill: UInt32, edge: UInt32) {
        let circle = CGRect(x: x - r, y: y - r, width: 2 * r, height: 2 * r)
        context.setFillColor(colour(fill).cgColor)
        context.fillEllipse(in: circle)
        context.setStrokeColor(colour(edge).cgColor)
        context.setLineWidth(max(1, r * 0.027))
        context.strokeEllipse(in: circle)
    }

    override func draw(_ rect: CGRect) {
        guard let context = UIGraphicsGetCurrentContext() else { return }
        if editing {
            drawGrid(context)
        }
        for i in 0..<controls {
            if controlHidden[i] && !editing {
                continue
            }
            context.saveGState()
            if controlHidden[i] {
                context.setAlpha(0.3)
            }
            if isStick(i) {
                let centre = editing ? CGPoint(x: cx[i], y: cy[i]) : stickCentre(i)
                disc(context, centre.x, centre.y, radius[i], fill: 0x2920_2a3a, edge: 0x779f_abc0)
                let dx = CGFloat(i == leftStick ? last.left_x : last.right_x)
                let dy = CGFloat(i == leftStick ? last.left_y : last.right_y)
                disc(context, centre.x + dx * radius[i] * 0.45, centre.y + dy * radius[i] * 0.45, radius[i] * 0.37,
                     fill: 0x552d_374d, edge: 0xaac9_d7f0)
            } else {
                let down = pressed.contains(i) || (i < buttons && last.buttons & buttonBits[i] != 0)
                disc(context, cx[i], cy[i], radius[i], fill: down ? 0x9928_3450 : 0x3c20_2a3a,
                     edge: down ? 0xe6d5_e3ff : 0x99c9_d7f0)
                let size = radius[i] * (i >= gunButton ? 0.34 : i >= 12 ? 0.40 : i >= 8 ? 0.50 : 0.70)
                let attributes: [NSAttributedString.Key: Any] = [
                    .font: UIFont.systemFont(ofSize: size, weight: i >= gunButton ? .bold : .medium),
                    .foregroundColor: colour(0xff00_0000 | labelColours[i]),
                ]
                let label = labels[i] as NSString
                let text = label.size(withAttributes: attributes)
                label.draw(at: CGPoint(x: cx[i] - text.width / 2, y: cy[i] - text.height / 2),
                           withAttributes: attributes)
                // A latching control carries a dot, lit while it is held.
                if isToggle(i) {
                    let r = max(3, radius[i] * 0.12)
                    let dot = CGRect(x: cx[i] + radius[i] * 0.62 - r, y: cy[i] - radius[i] * 0.62 - r,
                                     width: 2 * r, height: 2 * r)
                    context.setFillColor((latched.contains(i) ? UIColor.systemYellow : UIColor(white: 0.85, alpha: 0.6)).cgColor)
                    context.fillEllipse(in: dot)
                }
            }
            context.restoreGState()
            if editing && selected == i {
                context.setStrokeColor(UIColor.systemYellow.cgColor)
                context.setLineWidth(3)
                let r = radius[i] + 5
                context.strokeEllipse(in: CGRect(x: cx[i] - r, y: cy[i] - r, width: 2 * r, height: 2 * r))
            }
        }
    }
}

// As NX 18 does on the A20: hold 30 fps while iOS reports the phone hot (thermal state serious or critical) or in
// Low Power Mode, before iOS slows the whole device, and give the player's frame rate back 30 s after it cools.
// The ceiling is not saved, so the frame rate in settings stays the player's.
@MainActor final class HeatGovernor {
    static let shared = HeatGovernor()
    private let coolDown: CFTimeInterval = 30
    private var lastHot = -CFTimeInterval.infinity
    private var applied: Float = -1
    private(set) var reason: String?

    func tick() {
        let info = ProcessInfo.processInfo
        let now = CACurrentMediaTime()
        if info.thermalState == .serious || info.thermalState == .critical {
            lastHot = now
        }
        reason = info.isLowPowerModeEnabled ? "Low Power Mode" : now - lastHot < coolDown ? "phone hot" : nil
        let ceiling: Float = reason == nil ? 0 : 30
        if ceiling != applied {
            applied = ceiling
            IosSetFrameRateCeiling(ceiling)
        }
    }
}

@MainActor private final class TouchOverlayDriver {
    private var view: TouchOverlayView?

    // The game's window comes and goes (the launcher has one of its own), and SDL adds its Metal view after the
    // window, so the overlay is placed on top of whichever window is key, every tick.
    func tick() {
        let window = UIApplication.shared.connectedScenes
            .compactMap { $0 as? UIWindowScene }
            .flatMap(\.windows)
            .last { $0.isKeyWindow }
            ?? UIApplication.shared.windows.last { $0.isKeyWindow }
        HeatGovernor.shared.tick()
        guard let host = window?.rootViewController?.view else { return }
        let overlay = view ?? TouchOverlayView(frame: host.bounds)
        view = overlay
        if overlay.superview !== host {
            overlay.removeFromSuperview()
            overlay.frame = host.bounds
            host.addSubview(overlay)
        } else if host.subviews.last !== overlay {
            host.bringSubviewToFront(overlay)
        }
        overlay.setControlsVisible(IosTouchOverlayVisible())
    }
}

@MainActor private let driver = TouchOverlayDriver()

@_cdecl("IosTouchOverlayStart")
public func iosTouchOverlayStart() {
    // The game pumps the main run loop from its own loop, which fires this between frames.
    let timer = Timer(timeInterval: 0.1, repeats: true) { _ in MainActor.assumeIsolated { driver.tick() } }
    RunLoop.main.add(timer, forMode: .common)
}
