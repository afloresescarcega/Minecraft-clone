// Real keyboard/mouse input for live verification on macOS.
//
// Posts CoreGraphics HID events, which reach the game exactly like physical input
// (GLFW key callbacks, and raw mouse deltas while the cursor is captured).
// macOS drops these events silently unless the app hosting the agent's shell
// (Terminal, iTerm, T3 Code, Cursor, ...) is allowed in
// System Settings > Privacy & Security > Accessibility
// (named "Device Control and Data Access" on newer macOS). Restart that app after granting it.
//
// usage: input-driver check
//        input-driver <pid> hold <key> <seconds>
//        input-driver <pid> tap <key>
//        input-driver <pid> mouse <dx> <dy> [steps]   (points; +dx right, +dy down)
import AppKit
import ApplicationServices
import Foundation

let keyCodes: [String: CGKeyCode] = [
    "w": 13, "a": 0, "s": 1, "d": 2, "c": 8, "j": 38, "space": 49,
    "up": 126, "down": 125, "left": 123, "right": 124,
    "esc": 53, "f3": 99, "f4": 118,
]

func fail(_ message: String, _ code: Int32 = 1) -> Never {
    FileHandle.standardError.write((message + "\n").data(using: .utf8)!)
    exit(code)
}

let args = CommandLine.arguments
if args.count == 2 && args[1] == "check" {
    if AXIsProcessTrusted() {
        print("input: trusted")
        exit(0)
    }
    fail("input: NOT trusted. Synthetic input will be dropped.")
}
guard args.count >= 3, let pid = pid_t(args[1]) else { fail("bad arguments", 2) }
guard AXIsProcessTrusted() else { fail("input: NOT trusted; run `verify-memecraft input-check` for setup.") }
let source = CGEventSource(stateID: .hidSystemState)

func focusGame() {
    guard let app = NSRunningApplication(processIdentifier: pid) else { fail("no process \(pid)") }
    if NSWorkspace.shared.frontmostApplication?.processIdentifier != pid {
        app.activate(options: [])
        for _ in 0..<20 where NSWorkspace.shared.frontmostApplication?.processIdentifier != pid {
            usleep(100_000)
        }
        usleep(200_000) // let GLFW process the focus change before input arrives
    }
    if NSWorkspace.shared.frontmostApplication?.processIdentifier != pid {
        fail("game window is not focused; input would be ignored")
    }
}

func key(_ name: String, down: Bool) {
    guard let code = keyCodes[name] else { fail("unknown key \(name); known: \(keyCodes.keys.sorted())", 2) }
    CGEvent(keyboardEventSource: source, virtualKey: code, keyDown: down)!.post(tap: .cghidEventTap)
}

func mouse(_ dx: Double, _ dy: Double, _ steps: Int) {
    var location = CGEvent(source: nil)!.location
    let sx = dx / Double(steps), sy = dy / Double(steps)
    for _ in 0..<steps {
        location.x += sx
        location.y += sy
        let event = CGEvent(mouseEventSource: source, mouseType: .mouseMoved,
                            mouseCursorPosition: location, mouseButton: .left)!
        event.setIntegerValueField(.mouseEventDeltaX, value: Int64(sx.rounded()))
        event.setIntegerValueField(.mouseEventDeltaY, value: Int64(sy.rounded()))
        event.post(tap: .cghidEventTap)
        usleep(16_000)
    }
}

focusGame()
switch args[2] {
case "hold" where args.count == 5:
    guard let seconds = Double(args[4]), seconds > 0 else { fail("bad seconds", 2) }
    key(args[3], down: true)
    usleep(useconds_t(seconds * 1_000_000))
    key(args[3], down: false)
case "tap" where args.count == 4:
    key(args[3], down: true)
    usleep(60_000)
    key(args[3], down: false)
case "mouse" where args.count == 5 || args.count == 6:
    guard let dx = Double(args[3]), let dy = Double(args[4]) else { fail("bad mouse delta", 2) }
    mouse(dx, dy, args.count == 6 ? max(1, Int(args[5]) ?? 10) : 10)
default:
    fail("bad arguments", 2)
}
usleep(150_000) // let the game consume the events before a capture
