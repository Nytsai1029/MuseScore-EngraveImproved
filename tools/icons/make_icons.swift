/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

// Draws the app icon, the document icons, the logos and the clef of the loading panel.
//
// The drawing is a G clef made in one stroke with a rastrum, the five-nibbed pen which rules staves:
// a staff runs in from the left and winds into the clef. Its centre line is defined once (clefKnots);
// everything else is offset from it. The vermilion strand is the second line from the bottom, the G line.
//
// Usage (macOS only, needs nothing but the Xcode command line tools):
//   swift tools/icons/make_icons.swift [output root, default: the root of the repository]

import CoreGraphics
import CoreText
import Foundation
import ImageIO
import UniformTypeIdentifiers

// MARK: - Geometry

typealias Point = CGPoint

func + (a: Point, b: Point) -> Point { Point(x: a.x + b.x, y: a.y + b.y) }
func - (a: Point, b: Point) -> Point { Point(x: a.x - b.x, y: a.y - b.y) }
func * (a: Point, k: Double) -> Point { Point(x: a.x * k, y: a.y * k) }
func length(_ a: Point) -> Double { hypot(a.x, a.y) }

func smoothstep(_ x: Double) -> Double {
    let t = min(max(x, 0), 1)
    return t * t * (3 - 2 * t)
}

/// Natural cubic spline: the curvature of the stroke has no jumps.
func naturalSpline(_ t: [Double], _ v: [Double]) -> (Double) -> Double {
    let n = t.count
    var lower = [Double](repeating: 0, count: n)
    var diagonal = [Double](repeating: 1, count: n)
    var upper = [Double](repeating: 0, count: n)
    var m = [Double](repeating: 0, count: n)
    for i in 1..<(n - 1) {
        let h0 = t[i] - t[i - 1]
        let h1 = t[i + 1] - t[i]
        lower[i] = h0
        diagonal[i] = 2 * (h0 + h1)
        upper[i] = h1
        m[i] = 6 * ((v[i + 1] - v[i]) / h1 - (v[i] - v[i - 1]) / h0)
    }
    for i in 1..<n {
        let k = lower[i] / diagonal[i - 1]
        diagonal[i] -= k * upper[i - 1]
        m[i] -= k * m[i - 1]
    }
    m[n - 1] /= diagonal[n - 1]
    for i in stride(from: n - 2, through: 0, by: -1) {
        m[i] = (m[i] - upper[i] * m[i + 1]) / diagonal[i]
    }
    return { x in
        var i = 0
        while i < n - 2 && x > t[i + 1] { i += 1 }
        let h = t[i + 1] - t[i]
        let a = (t[i + 1] - x) / h
        let b = (x - t[i]) / h
        return a * v[i] + b * v[i + 1] + ((a * a * a - a) * m[i] + (b * b * b - b) * m[i + 1]) * h * h / 6
    }
}

/// Monotone cubic: the widths never leave the range of their knots.
func monotoneSpline(_ t: [Double], _ v: [Double]) -> (Double) -> Double {
    let n = t.count
    let h = (0..<(n - 1)).map { t[$0 + 1] - t[$0] }
    let slope = (0..<(n - 1)).map { (v[$0 + 1] - v[$0]) / h[$0] }
    var m = [Double](repeating: 0, count: n)
    for i in 1..<(n - 1) where slope[i - 1] * slope[i] > 0 {
        let w1 = 2 * h[i] + h[i - 1]
        let w2 = h[i] + 2 * h[i - 1]
        m[i] = (w1 + w2) / (w1 / slope[i - 1] + w2 / slope[i])
    }
    return { x in
        var i = 0
        while i < n - 2 && x > t[i + 1] { i += 1 }
        let u = min(max((x - t[i]) / h[i], 0), 1)
        let u2 = u * u
        let u3 = u2 * u
        return (2 * u3 - 3 * u2 + 1) * v[i] + (u3 - 2 * u2 + u) * h[i] * m[i]
               + (3 * u2 - 2 * u3) * v[i + 1] + (u3 - u2) * h[i] * m[i + 1]
    }
}

/// A point of the centre line. `half`: distance from there to the outermost strands. `line`: thickness of a strand.
struct Knot {
    var x: Double
    var y: Double
    var half: Double
    var line: Double
}

/// The centre line, in units of 1/1000 of the height of the clef or so; the staff enters at the height y = 480.
let clefKnots = [
    Knot(x: -900, y: 480, half: 72, line: 8),
    Knot(x: -300, y: 480, half: 72, line: 8),
    Knot(x: 40, y: 480, half: 70, line: 8.5),
    Knot(x: 200, y: 480, half: 63, line: 9),
    Knot(x: 340, y: 480, half: 52, line: 9.5),
    Knot(x: 460, y: 480, half: 41, line: 10),
    Knot(x: 566, y: 484, half: 33, line: 10.5),
    Knot(x: 652, y: 526, half: 31, line: 10.5),
    Knot(x: 684, y: 602, half: 32, line: 10.5),
    Knot(x: 646, y: 684, half: 32, line: 10.5),
    Knot(x: 558, y: 712, half: 32, line: 10.5),
    Knot(x: 458, y: 667, half: 33, line: 11),
    Knot(x: 426, y: 568, half: 35, line: 11.5),
    Knot(x: 478, y: 444, half: 35, line: 11),
    Knot(x: 578, y: 338, half: 32, line: 10.5),
    Knot(x: 638, y: 238, half: 28, line: 9.5),
    Knot(x: 622, y: 177, half: 26, line: 9),
    Knot(x: 583, y: 156, half: 25, line: 8.5),
    Knot(x: 546, y: 184, half: 25, line: 8.5),
    Knot(x: 532, y: 252, half: 25, line: 8.5),
    Knot(x: 544, y: 384, half: 26, line: 8.5),
    Knot(x: 572, y: 540, half: 27, line: 9),
    Knot(x: 602, y: 716, half: 27, line: 9),
    Knot(x: 598, y: 826, half: 26, line: 9),
    Knot(x: 528, y: 876, half: 24, line: 8.5),
    Knot(x: 462, y: 812, half: 22, line: 8.5),
]

/// The stroke ends in a ball, which is as wide as the last nibs are apart, or a little more.
let clefBallRadius = 33.0

struct Stroke {
    struct Crossing {
        var under: Int
        var over: Int
    }

    var point: [Point] = []
    var normal: [Point] = []   // to the right of the direction of the pen
    var half: [Double] = []
    var line: [Double] = []
    var crossings: [Crossing] = []

    /// One sample per unit of length.
    init(_ knots: [Knot]) {
        var t = [0.0]
        for i in 1..<knots.count {
            t.append(t[i - 1] + pow(hypot(knots[i].x - knots[i - 1].x, knots[i].y - knots[i - 1].y), 0.75))
        }
        let fx = naturalSpline(t, knots.map(\.x))
        let fy = naturalSpline(t, knots.map(\.y))
        let fHalf = monotoneSpline(t, knots.map(\.half))
        let fLine = monotoneSpline(t, knots.map(\.line))

        let steps = 100_000
        var previous = Point(x: fx(0), y: fy(0))
        var travelled = 0.0
        for i in 0...steps {
            let u = t.last! * Double(i) / Double(steps)
            let p = Point(x: fx(u), y: fy(u))
            travelled += length(p - previous)
            previous = p
            if travelled >= Double(point.count) || i == 0 {
                point.append(p)
                half.append(fHalf(u))
                line.append(fLine(u))
            }
        }
        for i in point.indices {
            let d = point[min(i + 1, point.count - 1)] - point[max(i - 1, 0)]
            normal.append(Point(x: -d.y / length(d), y: d.x / length(d)))
        }
        findCrossings()
    }

    private mutating func findCrossings() {
        func side(_ a: Point, _ b: Point, _ c: Point) -> Double {
            (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)
        }
        let step = 4
        let index = Array(stride(from: 0, to: point.count - step, by: step))
        for (k, i) in index.enumerated() {
            for j in index.dropFirst(k + 2) {
                let (a, b, c, d) = (point[i], point[i + step], point[j], point[j + step])
                if side(a, b, c) * side(a, b, d) < 0 && side(c, d, a) * side(c, d, b) < 0 {
                    crossings.append(Crossing(under: i, over: j))
                }
            }
        }
    }

    /// Where a line beside the centre line passes below a later part of the stroke: it fades from `start` to `from`,
    /// is hidden from there to `to`, and has emerged again at `end`.
    struct Cover {
        var start: Int
        var from: Int
        var to: Int
        var end: Int

        func visibility(_ i: Int) -> Double {
            if i <= start || i >= end { return 1 }
            if i >= from && i <= to { return 0 }
            return i < from ? Double(from - i) / Double(from - start) : Double(i - to) / Double(end - to)
        }
    }

    /// One for each crossing, in the order of the crossings. The line ends at a distance of `gap` from the part which passes over.
    func covers(_ line: [Point], gap: Double, fade: Double) -> [Cover] {
        let reach = 190
        var result: [Cover] = []
        for c in crossings {
            let near = max(c.under - reach, 0)...min(c.under + reach, line.count - 1)
            let over = max(c.over - reach, 0)...min(c.over + reach, line.count - 1)
            let distance = near.map { i in
                over.map { j in length(line[i] - point[j]) - half[j] - self.line[j] / 2 }.min()! - gap
            }
            let from = near.lowerBound + distance.firstIndex { $0 <= 0 }!
            let to = near.lowerBound + distance.lastIndex { $0 <= 0 }!
            func emerged(_ first: Int, _ step: Int) -> Int {
                var travelled = 0.0
                var i = first
                while near.contains(i + step) && travelled < 2 * fade && distance[i - near.lowerBound] < fade {
                    travelled += length(line[i + step] - line[i])
                    i += step
                }
                return i
            }
            result.append(Cover(start: emerged(from, -1), from: from, to: to, end: emerged(to, 1)))
        }
        // What shows between two crossings close to each other is a crumb, not a line
        for i in 1..<result.count where length(line[result[i].from] - line[result[i - 1].to]) < 2.6 * fade {
            result[i].from = result[i - 1].to
            result[i].start = result[i - 1].to - 1
        }
        return result
    }
}

// MARK: - Display list, with one writer for SVG and one for bitmaps

struct Color {
    var r: Double
    var g: Double
    var b: Double
    var a: Double = 1

    init(_ hex: Int, _ alpha: Double = 1) {
        r = Double((hex >> 16) & 255) / 255
        g = Double((hex >> 8) & 255) / 255
        b = Double(hex & 255) / 255
        a = alpha
    }

    func mixed(_ other: Color, _ k: Double) -> Color {
        var c = self
        c.r += (other.r - r) * k
        c.g += (other.g - g) * k
        c.b += (other.b - b) * k
        c.a += (other.a - a) * k
        return c
    }

    func opacity(_ alpha: Double) -> Color {
        var c = self
        c.a *= alpha
        return c
    }

    var hex: String { String(format: "#%02X%02X%02X", Int(r * 255 + 0.5), Int(g * 255 + 0.5), Int(b * 255 + 0.5)) }
    var cg: CGColor { CGColor(srgbRed: r, green: g, blue: b, alpha: a) }
}

typealias Stops = [(Double, Color)]

enum Paint {
    case solid(Color)
    case linear(Point, Point, Stops)
    case radial(Point, Double, Stops)
}

enum Shape {
    case fill(CGPath, Paint)
    case stroke(CGPath, Double, Paint)
    /// Only in bitmaps: SVG Tiny has no filters.
    case shadow(CGPath, offset: Double, blur: Double, Color)
    case group([Shape], CGAffineTransform)
}

func number(_ x: Double) -> String {
    var s = String(format: "%.2f", x)
    while s.hasSuffix("0") { s.removeLast() }
    if s.hasSuffix(".") { s.removeLast() }
    return s == "-0" ? "0" : s
}

func pathData(_ path: CGPath) -> String {
    var s = ""
    func add(_ command: String, _ points: [Point]) {
        s += command + points.map { number($0.x) + " " + number($0.y) }.joined(separator: " ")
    }
    path.applyWithBlock { e in
        let p = e.pointee.points
        switch e.pointee.type {
        case .moveToPoint: add("M", [p[0]])
        case .addLineToPoint: add("L", [p[0]])
        case .addQuadCurveToPoint: add("Q", [p[0], p[1]])
        case .addCurveToPoint: add("C", [p[0], p[1], p[2]])
        case .closeSubpath: s += "Z"
        @unknown default: break
        }
    }
    return s
}

struct SvgWriter {
    let prefix: String
    var defs: [String] = []
    var body: [String] = []

    init(prefix: String) { self.prefix = prefix }

    mutating func reference(_ paint: Paint, _ attribute: String) -> String {
        func stopTags(_ stops: Stops) -> String {
            stops.map { at, c in
                "<stop offset=\"\(number(at))\" stop-color=\"\(c.hex)\"" + (c.a < 1 ? " stop-opacity=\"\(number(c.a))\"" : "") + "/>"
            }.joined()
        }
        let id = "\(prefix)\(defs.count)"
        switch paint {
        case .solid(let c):
            return "\(attribute)=\"\(c.hex)\"" + (c.a < 1 ? " \(attribute)-opacity=\"\(number(c.a))\"" : "")
        case .linear(let a, let b, let stops):
            defs.append("<linearGradient id=\"\(id)\" x1=\"\(number(a.x))\" y1=\"\(number(a.y))\" x2=\"\(number(b.x))\""
                        + " y2=\"\(number(b.y))\" gradientUnits=\"userSpaceOnUse\">\(stopTags(stops))</linearGradient>")
        case .radial(let c, let r, let stops):
            defs.append("<radialGradient id=\"\(id)\" cx=\"\(number(c.x))\" cy=\"\(number(c.y))\" r=\"\(number(r))\""
                        + " gradientUnits=\"userSpaceOnUse\">\(stopTags(stops))</radialGradient>")
        }
        return "\(attribute)=\"url(#\(id))\""
    }

    mutating func add(_ shapes: [Shape]) {
        for shape in shapes {
            switch shape {
            case .fill(let path, let paint):
                body.append("<path d=\"\(pathData(path))\" \(reference(paint, "fill"))/>")
            case .stroke(let path, let width, let paint):
                body.append("<path d=\"\(pathData(path))\" fill=\"none\" stroke-width=\"\(number(width))\" \(reference(paint, "stroke"))/>")
            case .shadow:
                break
            case .group(let inner, let t):
                body.append("<g transform=\"matrix(\([t.a, t.b, t.c, t.d, t.tx, t.ty].map { String(format: "%.5g", $0) }.joined(separator: " ")))\">")
                add(inner)
                body.append("</g>")
            }
        }
    }

    static func document(_ shapes: [Shape], size: Double, prefix: String) -> String {
        var w = SvgWriter(prefix: prefix)
        w.add(shapes)
        let s = number(size)
        return "<svg width=\"\(s)\" height=\"\(s)\" viewBox=\"0 0 \(s) \(s)\" fill=\"none\" xmlns=\"http://www.w3.org/2000/svg\">\n<defs>\n"
               + w.defs.joined(separator: "\n") + "\n</defs>\n" + w.body.joined(separator: "\n") + "\n</svg>\n"
    }
}

let sRGB = CGColorSpace(name: CGColorSpace.sRGB)!

func paint(_ shapes: [Shape], in ctx: CGContext) {
    func gradient(_ stops: Stops) -> CGGradient {
        CGGradient(colorsSpace: sRGB, colors: stops.map(\.1.cg) as CFArray, locations: stops.map { CGFloat($0.0) })!
    }
    func apply(_ paint: Paint) {
        let options: CGGradientDrawingOptions = [.drawsBeforeStartLocation, .drawsAfterEndLocation]
        switch paint {
        case .solid(let c):
            ctx.setFillColor(c.cg)
            ctx.fill(ctx.boundingBoxOfClipPath)
        case .linear(let a, let b, let stops):
            ctx.drawLinearGradient(gradient(stops), start: a, end: b, options: options)
        case .radial(let c, let r, let stops):
            ctx.drawRadialGradient(gradient(stops), startCenter: c, startRadius: 0, endCenter: c, endRadius: r, options: options)
        }
    }
    for shape in shapes {
        ctx.saveGState()
        switch shape {
        case .fill(let path, .solid(let c)):
            ctx.setFillColor(c.cg)
            ctx.addPath(path)
            ctx.fillPath()
        case .fill(let path, let p):
            ctx.addPath(path)
            ctx.clip()
            apply(p)
        case .stroke(let path, let width, let p):
            ctx.addPath(path)
            ctx.setLineWidth(width)
            ctx.replacePathWithStrokedPath()
            ctx.clip()
            apply(p)
        case .shadow(let path, let offset, let blur, let c):
            // The shadow alone: what casts it is out of the picture. The offset and blur of a shadow are in pixels.
            let scale = hypot(ctx.ctm.a, ctx.ctm.b)
            let away = 20_000.0
            ctx.setShadow(offset: CGSize(width: away * scale, height: -offset * scale), blur: blur * scale, color: c.cg)
            ctx.translateBy(x: -away, y: 0)
            ctx.setFillColor(CGColor(gray: 0, alpha: 1))
            ctx.addPath(path)
            ctx.fillPath()
        case .group(let inner, let transform):
            ctx.concatenate(transform)
            paint(inner, in: ctx)
        }
        ctx.restoreGState()
    }
}

func bitmap(width: Int, height: Int, _ draw: (CGContext) -> Void) -> CGImage {
    let ctx = CGContext(data: nil, width: width, height: height, bitsPerComponent: 8, bytesPerRow: 0, space: sRGB,
                        bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
    ctx.translateBy(x: 0, y: CGFloat(height))
    ctx.scaleBy(x: 1, y: -1)
    ctx.interpolationQuality = .high
    draw(ctx)
    return ctx.makeImage()!
}

/// Draws a square picture of `size` units.
func bitmap(_ shapes: [Shape], size: Double, pixels: Int) -> CGImage {
    bitmap(width: pixels, height: pixels) { ctx in
        ctx.scaleBy(x: Double(pixels) / size, y: Double(pixels) / size)
        paint(shapes, in: ctx)
    }
}

func pngData(_ image: CGImage) -> Data {
    let data = NSMutableData()
    let destination = CGImageDestinationCreateWithData(data, UTType.png.identifier as CFString, 1, nil)!
    CGImageDestinationAddImage(destination, image, nil)
    CGImageDestinationFinalize(destination)
    return data as Data
}

// MARK: - The clef

let ivory: Stops = [(0, Color(0xFFFDF5)), (0.55, Color(0xFBF3E1)), (1, Color(0xEADFC6))]
let vermilion: Stops = [(0, Color(0xFF6A45)), (0.55, Color(0xEE4A2B)), (1, Color(0xD9381E))]

func color(_ stops: Stops, at x: Double) -> Color {
    for i in 1..<stops.count where x <= stops[i].0 {
        return stops[i - 1].1.mixed(stops[i].1, max(0, (x - stops[i - 1].0) / (stops[i].0 - stops[i - 1].0)))
    }
    return stops.last!.1
}

struct ClefStyle {
    /// Places of the strands across the stroke, -1 (top of the staff) ... 1, and which of them is the G line
    var strands: [Double] = [-1, -0.5, 0, 0.5, 1]
    var gLine = 3
    /// For small sizes: only the staff has strands, the clef is one broad stroke.
    var solid = false
    var staffHalf: Double?     // instead of Knot.half in the staff of a solid clef
    var staffLine: Double?     // instead of Knot.line in the staff of a solid clef
    var weight = 1.0           // factor for the thickness of the strands, or for the width of a solid clef
    var gWeight = 1.0          // the same for the G line, on top of `weight`
    var leastWidth = 0.0       // of a solid clef
    var gap = 5.0              // clear space beside the part of the stroke which passes over
    var fade = 26.0            // length over which the part below emerges
    var ballRadius = clefBallRadius
    var ink = ivory
    var accent = vermilion
    var start = 0
    var shadowSteps = 6
    var shadow = Color(0x020817, 0.42)
    var step = 14.0            // length of the curves of which the outlines are made
}

/// The outline of a band beside the centre line, as smooth curves
func band(_ s: Stroke, _ range: ClosedRange<Int>, step: Double, from lower: (Int) -> Double, to upper: (Int) -> Double) -> CGPath {
    let count = max(1, Int((Double(range.count) / step).rounded(.up)))
    let index = (0...count).map { range.lowerBound + (range.count - 1) * $0 / count }
    func edge(_ offset: (Int) -> Double) -> [(Point, Point)] {
        func at(_ i: Int) -> Point { s.point[i] + s.normal[i] * offset(i) }
        return index.map { i in
            let a = max(i - 2, 0)
            let b = min(i + 2, s.point.count - 1)
            return (at(i), (at(b) - at(a)) * (1 / Double(b - a)))
        }
    }
    let path = CGMutablePath()
    func follow(_ e: [(Point, Point)], _ steps: [Double]) {
        for i in 1..<e.count {
            let h = steps[i - 1] / 3
            path.addCurve(to: e[i].0, control1: e[i - 1].0 + e[i - 1].1 * h, control2: e[i].0 - e[i].1 * h)
        }
    }
    let there = edge(upper)
    let back = Array(edge(lower).reversed())
    let steps = (0..<count).map { Double(index[$0 + 1] - index[$0]) }
    path.move(to: there[0].0)
    follow(there, steps)
    path.addLine(to: back[0].0)
    follow(back, steps.reversed().map { -$0 })
    path.closeSubpath()
    return path
}

func clefShapes(_ s: Stroke, _ style: ClefStyle) -> [Shape] {
    let last = s.point.count - 1
    let top = 150.0
    let bottom = 890.0
    var shapes: [Shape] = []

    // One stroke of the drawing: a strand of the staff and the clef, or the broad stroke of a solid clef
    struct Strand {
        var range: ClosedRange<Int>
        var offset: (Int) -> Double
        var width: (Int) -> Double
        var stops: Stops
    }
    var stroke = s
    var strands: [Strand] = []
    if style.solid {
        // The staff passes below the clef where it meets it, and so do its strands end there
        let meeting = s.crossings[0].under
        let staffHalf = style.staffHalf!
        let staffLine = style.staffLine!
        stroke.half = s.half.indices.map { max(s.half[$0] * style.weight, (style.leastWidth - s.line[$0]) / 2) }
        for (n, place) in style.strands.enumerated() {
            strands.append(Strand(range: style.start...meeting, offset: { _ in staffHalf * place }, width: { _ in staffLine },
                                  stops: n == style.gLine ? style.accent : style.ink))
        }
        strands.append(Strand(range: meeting...last, offset: { _ in 0 }, width: { 2 * stroke.half[$0] + stroke.line[$0] },
                              stops: style.ink))
    } else {
        stroke.line = s.line.map { $0 * style.weight }
        for (n, place) in style.strands.enumerated() {
            let weight = n == style.gLine ? style.gWeight : 1
            strands.append(Strand(range: style.start...last, offset: { stroke.half[$0] * place }, width: { stroke.line[$0] * weight },
                                  stops: n == style.gLine ? style.accent : style.ink))
        }
    }

    // A soft shadow below the whole stroke: a stack of bands, because SVG Tiny has no blur
    for k in 0..<style.shadowSteps {
        let spread = 26.0 * (1 - Double(k) / Double(max(style.shadowSteps - 1, 1))) - 4
        let path = band(stroke, style.start...last, step: 2 * style.step, from: { -stroke.half[$0] - stroke.line[$0] / 2 - spread },
                        to: { stroke.half[$0] + stroke.line[$0] / 2 + spread })
        shapes.append(.group([.fill(path, .solid(style.shadow.opacity(1 / Double(style.shadowSteps))))],
                             CGAffineTransform(translationX: 0, y: 16)))
    }

    for strand in strands {
        func center(_ i: Int) -> Point { stroke.point[i] + stroke.normal[i] * strand.offset(i) }
        func piece(_ a: Int, _ b: Int) -> CGPath {
            band(stroke, a...b, step: style.step, from: { strand.offset($0) - strand.width($0) / 2 },
                 to: { strand.offset($0) + strand.width($0) / 2 })
        }
        let covers = stroke.covers((0...last).map(center), gap: style.gap, fade: style.fade)
        let visible = (0...last).map { i in covers.map { $0.visibility(i) }.min()! }

        var i = strand.range.lowerBound
        let end = strand.range.upperBound
        while i <= end {
            var j = i
            if visible[i] <= 0 {
                while j < end && visible[j + 1] <= 0 { j += 1 }
            } else if visible[i] >= 1 {
                while j < end && visible[j + 1] >= 1 { j += 1 }
                // reaches a little into the faded pieces, so that no seam shows
                let path = piece(max(i - 3, strand.range.lowerBound), min(j + 3, end))
                shapes.append(.fill(path, .linear(Point(x: 0, y: top), Point(x: 0, y: bottom), strand.stops)))
            } else {
                while j < end && visible[j + 1] > 0 && visible[j + 1] < 1 { j += 1 }
                if j > i {
                    let a = center(i)
                    let b = center(j)
                    let base = color(strand.stops, at: ((a.y + b.y) / 2 - top) / (bottom - top))
                    let axis = (b - a) * (1 / pow(length(b - a), 2))
                    let faded: Stops = (0...6).map { k in
                        let m = i + (j - i) * k / 6
                        let d = center(m) - a
                        return (min(max(d.x * axis.x + d.y * axis.y, 0), 1), base.opacity(smoothstep(visible[m])))
                    }
                    shapes.append(.fill(piece(i, j), .linear(a, b, faded)))
                }
            }
            i = j + 1
        }
    }

    let r = style.ballRadius
    let ball = stroke.point[last]
    shapes.append(.fill(CGPath(ellipseIn: CGRect(x: ball.x - r, y: ball.y - r, width: 2 * r, height: 2 * r), transform: nil),
                        .linear(Point(x: ball.x, y: ball.y - r), Point(x: ball.x, y: ball.y + r), style.accent)))
    return shapes
}

// MARK: - The tile

/// The outline of a macOS app icon in a square of `size`.
func squircle(_ rect: CGRect) -> CGPath {
    // The continuous corner of the macOS icon grid, for a side of 824
    let k = rect.width / 824
    let r = 185.4 * k
    let c: [(Double, Double)] = [(1.528665, 0), (1.08849296, 0), (0.86840694, 0), (0.63149379, 0.07491139),
                                 (0.37282383, 0.16905956), (0.16905956, 0.37282383), (0.07491139, 0.63149379),
                                 (0, 0.86840694), (0, 1.08849296), (0, 1.528665)]
    let path = CGMutablePath()
    // corner by corner, clockwise, starting at the top left
    let corners: [(Point, Point, Point)] = [
        (Point(x: rect.minX, y: rect.minY), Point(x: 0, y: 1), Point(x: 1, y: 0)),
        (Point(x: rect.maxX, y: rect.minY), Point(x: -1, y: 0), Point(x: 0, y: 1)),
        (Point(x: rect.maxX, y: rect.maxY), Point(x: 0, y: -1), Point(x: -1, y: 0)),
        (Point(x: rect.minX, y: rect.maxY), Point(x: 1, y: 0), Point(x: 0, y: -1)),
    ]
    for (n, (corner, along, across)) in corners.enumerated() {
        func at(_ i: Int) -> Point { corner + along * (c[i].0 * r) + across * (c[i].1 * r) }
        if n == 0 { path.move(to: at(0)) } else { path.addLine(to: at(0)) }
        path.addCurve(to: at(3), control1: at(1), control2: at(2))
        path.addCurve(to: at(6), control1: at(4), control2: at(5))
        path.addCurve(to: at(9), control1: at(7), control2: at(8))
    }
    path.closeSubpath()
    return path
}

let clefStroke = Stroke(clefKnots)
let clefTop = 148.0
let clefHeight = 740.0
let clefCenter = 554.0
let staffHeight = 480.0

/// Where the clef stands in a picture, and how much of it is drawn there
struct Placement {
    var height: Double         // of the clef
    var center: Double         // of the clef, from the left
    var staffY: Double         // of the middle line of the staff
    var stroke = clefStroke
    var clef = ClefStyle()

    var scale: Double { height / clefHeight }

    /// The drawing, with a staff which begins at `left`
    func shapes(from left: Double) -> [Shape] {
        let t = CGAffineTransform(a: scale, b: 0, c: 0, d: scale, tx: center - clefCenter * scale, ty: staffY - staffHeight * scale)
        var style = clef
        style.start = stroke.point.firstIndex { $0.x >= (left - t.tx) / scale }!
        return [.group(clefShapes(stroke, style), t)]
    }

    /// For small sizes, on the pixel grid: a solid clef, and straight lines for the staff. All lengths are in pixels.
    static func small(height: Double, center: Double, staffY: Double, widen: Double, weight: Double, least: Double = 0,
                      gap: Double, fade: Double, pitch: Double, line: Double = 1, lines: Int, ball: Double) -> Placement {
        // The clef is made wider; the staff keeps its shape and moves along.
        let knots = clefKnots.map { knot in
            var k = knot
            k.x = clefCenter + (max(knot.x, 460) - clefCenter) * widen + min(knot.x - 460, 0)
            return k
        }
        var p = Placement(height: height, center: center, staffY: staffY, stroke: Stroke(knots))
        p.clef.solid = true
        p.clef.strands = (0..<lines).map { Double($0) - Double(lines - 1) / 2 }
        p.clef.gLine = lines == 5 ? 3 : 1
        p.clef.staffHalf = pitch / p.scale
        p.clef.staffLine = line / p.scale
        p.clef.weight = weight
        p.clef.leastWidth = least / p.scale
        p.clef.gap = gap / p.scale
        p.clef.fade = fade / p.scale
        p.clef.ballRadius = ball / p.scale
        return p
    }

    /// For sizes in between: three strands
    static func three(height: Double, center: Double, staffY: Double) -> Placement {
        var p = Placement(height: height, center: center, staffY: staffY)
        p.clef.strands = [-1, 0, 1]
        p.clef.gLine = 1
        p.clef.weight = 2.5
        p.clef.gWeight = 0.6
        p.clef.gap = 8
        return p
    }
}

// MARK: - The pictures

/// `size`: of the picture; `inset`: from there to the tile
func tile(size: Double, inset: Double, rim: Double, _ placement: Placement) -> [Shape] {
    let unit = size / 1024
    let r = CGRect(x: inset, y: inset, width: size - 2 * inset, height: size - 2 * inset)
    let outline = squircle(r)
    func at(_ x: Double, _ y: Double) -> Point { Point(x: r.minX + r.width * x, y: r.minY + r.height * y) }
    let body: Stops = [(0, Color(0x285CB4)), (0.40, Color(0x194390)), (0.76, Color(0x0E2A64)), (1, Color(0x081B45))]
    let glow: Stops = [(0, Color(0x5C97EC, 0.34)), (0.5, Color(0x3F78D6, 0.12)), (1, Color(0x2A60BE, 0))]
    let edge: Stops = [(0, Color(0xFFFFFF, 0.55)), (0.3, Color(0xCFE2FF, 0.14)), (0.7, Color(0xCFE2FF, 0.05)), (1, Color(0xCFE2FF, 0.22))]
    var shapes: [Shape] = [
        .shadow(outline, offset: 12 * unit, blur: 30 * unit, Color(0x030A1E, 0.42)),
        .fill(outline, .linear(at(0.35, 0), at(0.65, 1), body)),
        .fill(outline, .radial(at(0.56, 0.42), r.width * 0.55, glow)),
    ]
    shapes += placement.shapes(from: r.minX)
    if rim > 0 {
        shapes.append(.stroke(squircle(r.insetBy(dx: rim / 2, dy: rim / 2)), rim, .linear(at(0.2, 0), at(0.8, 1), edge)))
    }
    return shapes
}

/// The app icon for a size in pixels
func appIcon(_ pixels: Int) -> CGImage {
    let shapes: [Shape]
    var size = Double(pixels)
    switch pixels {
    case 16:
        shapes = tile(size: 16, inset: 1, rim: 0, .small(height: 11.8, center: 9.6, staffY: 7.5, widen: 1.45, weight: 0.85, least: 1.1,
                                                         gap: 0.3, fade: 0.1, pitch: 2, lines: 3, ball: 1.1))
    case 24:
        shapes = tile(size: 24, inset: 2, rim: 0, .small(height: 17.2, center: 13.8, staffY: 11.5, widen: 1.3, weight: 0.9, least: 1.5,
                                                         gap: 0.5, fade: 0.3, pitch: 2, lines: 3, ball: 1.5))
    case 32:
        shapes = tile(size: 32, inset: 2, rim: 0, .small(height: 24, center: 18, staffY: 14.5, widen: 1.18, weight: 0.88, least: 1.8,
                                                         gap: 0.6, fade: 0.4, pitch: 3, lines: 3, ball: 1.9))
    case 48:
        shapes = tile(size: 48, inset: 4, rim: 0.6, .small(height: 34, center: 26.5, staffY: 21.5, widen: 1.12, weight: 0.85, least: 2.4,
                                                           gap: 0.7, fade: 0.8, pitch: 2, lines: 5, ball: 2.3))
    case 64:
        shapes = tile(size: 64, inset: 6, rim: 0.7, .small(height: 43, center: 35, staffY: 29.5, widen: 1.1, weight: 0.8,
                                                           gap: 0.8, fade: 1.2, pitch: 3, lines: 5, ball: 2.8))
    case 96:
        shapes = tile(size: 96, inset: 9, rim: 0.8, .small(height: 62, center: 52.5, staffY: 44.5, widen: 1.05, weight: 0.8,
                                                           gap: 1, fade: 2, pitch: 4, line: 1.25, lines: 5, ball: 3.6))
    case 128:
        shapes = tile(size: 128, inset: 12, rim: 1, .small(height: 82, center: 70, staffY: 59, widen: 1.03, weight: 0.8,
                                                           gap: 1.2, fade: 3, pitch: 6, line: 2, lines: 5, ball: 4.7))
    default:
        size = 1024
        shapes = tile(size: 1024, inset: 100, rim: 4, Placement(height: 651, center: 556, staffY: 480))
    }
    return bitmap(shapes, size: size, pixels: pixels)
}

/// The tile alone, without a margin for a shadow, for SVG
func logo(size: Double, inset: Double, threeStrands: Bool) -> [Shape] {
    let k = (size - 2 * inset) / 824
    func at(_ x: Double) -> Double { inset + (x - 100) * k }
    var p = threeStrands ? Placement.three(height: 651 * k, center: at(556), staffY: at(480))
                         : Placement(height: 651 * k, center: at(556), staffY: at(480))
    p.clef.shadowSteps = 5
    p.clef.step = 24
    return tile(size: size, inset: inset, rim: 4 * k, p)
}

/// Text as an outline: `x` is its left edge, `y` its baseline.
func text(_ string: String, font name: String, size: Double, tracking: Double, x: Double, y: Double) -> CGPath {
    let font = CTFontCreateWithName(name as CFString, size, nil)
    let attributes = [kCTFontAttributeName: font, kCTKernAttributeName: tracking as CFNumber] as CFDictionary
    let line = CTLineCreateWithAttributedString(CFAttributedStringCreate(nil, string as CFString, attributes)!)
    let path = CGMutablePath()
    for run in CTLineGetGlyphRuns(line) as! [CTRun] {
        for i in 0..<CTRunGetGlyphCount(run) {
            var glyph = CGGlyph()
            var position = CGPoint.zero
            CTRunGetGlyphs(run, CFRange(location: i, length: 1), &glyph)
            CTRunGetPositions(run, CFRange(location: i, length: 1), &position)
            if let outline = CTFontCreatePathForGlyph(font, glyph, nil) {
                path.addPath(outline, transform: CGAffineTransform(a: 1, b: 0, c: 0, d: -1, tx: x + position.x, ty: y - position.y))
            }
        }
    }
    return path
}

struct DocumentKind {
    var folder: String
    var label: String
    var badge: Stops
}

let ruriInk: Stops = [(0, Color(0x2F6ACB)), (0.5, Color(0x1E50A2)), (1, Color(0x0F2C69))]

/// A sheet with a folded corner. All lengths are in the units of the picture.
func document(size: Double, page: CGRect, corner: Double, fold: Double, line: Double, _ placement: Placement,
              badge: (String, Stops)?) -> [Shape] {
    let unit = size / 512
    let (l, t, r, b) = (page.minX, page.minY, page.maxX, page.maxY)
    let sheet = CGMutablePath()
    sheet.move(to: Point(x: l + corner, y: t))
    sheet.addLine(to: Point(x: r - fold, y: t))
    sheet.addLine(to: Point(x: r, y: t + fold))
    sheet.addArc(tangent1End: Point(x: r, y: b), tangent2End: Point(x: l, y: b), radius: corner)
    sheet.addArc(tangent1End: Point(x: l, y: b), tangent2End: Point(x: l, y: t), radius: corner)
    sheet.addArc(tangent1End: Point(x: l, y: t), tangent2End: Point(x: r, y: t), radius: corner)
    sheet.closeSubpath()
    let flap = CGMutablePath()
    flap.move(to: Point(x: r - fold, y: t))
    flap.addArc(tangent1End: Point(x: r - fold, y: t + fold), tangent2End: Point(x: r, y: t + fold), radius: corner * 0.7)
    flap.addLine(to: Point(x: r, y: t + fold))
    flap.closeSubpath()
    let flapShadow = CGMutablePath()
    flapShadow.move(to: Point(x: r - fold, y: t + fold * 0.2))
    flapShadow.addLine(to: Point(x: r - fold * 1.12, y: t + fold * 1.14))
    flapShadow.addLine(to: Point(x: r, y: t + fold * 1.2))
    flapShadow.addLine(to: Point(x: r, y: t + fold))
    flapShadow.closeSubpath()

    var p = placement
    p.clef.ink = ruriInk
    p.clef.shadow = Color(0x1E3A78, 0.11)
    var shapes: [Shape] = [
        .shadow(sheet, offset: 7 * unit, blur: 18 * unit, Color(0x0A1430, 0.34)),
        .fill(sheet, .linear(Point(x: 0, y: t), Point(x: 0, y: b), [(0, Color(0xFFFFFF)), (0.6, Color(0xFCF9F1)), (1, Color(0xF2ECDD))])),
    ]
    shapes += p.shapes(from: l)
    if let (label, stops) = badge {
        let pill = CGRect(x: 144, y: 386, width: 224, height: 56)
        let outline = text(label, font: "HelveticaNeue-Bold", size: 30, tracking: 3, x: 0, y: 0)
        let box = outline.boundingBoxOfPath
        var move = CGAffineTransform(translationX: pill.midX - box.midX, y: pill.midY - box.midY)
        shapes.append(.fill(CGPath(roundedRect: pill, cornerWidth: 28, cornerHeight: 28, transform: nil),
                            .linear(Point(x: 0, y: pill.minY), Point(x: 0, y: pill.maxY), stops)))
        shapes.append(.fill(outline.copy(using: &move)!, .solid(Color(0xFBF3E1))))
    }
    shapes += [
        .fill(flapShadow, .linear(Point(x: r - fold * 0.5, y: t + fold * 0.5), Point(x: r - fold * 0.62, y: t + fold * 0.62 + fold * 0.5),
                                  [(0, Color(0x0C1A3C, 0.18)), (1, Color(0x0C1A3C, 0))])),
        .fill(flap, .linear(Point(x: r - fold, y: t + fold), Point(x: r - fold * 0.5, y: t + fold * 0.5),
                            [(0, Color(0xE3DCCB)), (0.6, Color(0xF5F0E4)), (1, Color(0xFFFFFF))])),
        .stroke(flap, line * 0.7, .solid(Color(0x142856, 0.16))),
        .stroke(sheet, line, .solid(Color(0x12244E, 0.22))),
    ]
    return shapes
}

func documentIcon(_ kind: DocumentKind, _ pixels: Int, svg: Bool = false) -> [Shape] {
    func page(_ x: Double, _ y: Double) -> CGRect { CGRect(x: x, y: y, width: Double(pixels) - 2 * x, height: Double(pixels) - 2 * y) }
    let size = Double(pixels)
    switch pixels {
    case 16:
        return document(size: size, page: page(2, 1), corner: 1.2, fold: 4, line: 0.8,
                        .small(height: 11, center: 8.7, staffY: 7.5, widen: 1.3, weight: 0.85, least: 1.1,
                               gap: 0.3, fade: 0.1, pitch: 2, lines: 3, ball: 1.1), badge: nil)
    case 24:
        return document(size: size, page: page(3, 1), corner: 1.6, fold: 6, line: 0.9,
                        .small(height: 16.5, center: 13, staffY: 11.5, widen: 1.2, weight: 0.9, least: 1.5,
                               gap: 0.5, fade: 0.3, pitch: 2, lines: 3, ball: 1.5), badge: nil)
    case 32:
        return document(size: size, page: page(4, 1), corner: 2, fold: 8, line: 1,
                        .small(height: 23, center: 17.6, staffY: 14.5, widen: 1.1, weight: 0.88, least: 1.8,
                               gap: 0.6, fade: 0.4, pitch: 3, lines: 3, ball: 1.9), badge: nil)
    case 48:
        return document(size: size, page: page(7, 3), corner: 3, fold: 10, line: 1,
                        .small(height: 32, center: 26, staffY: 21.5, widen: 1.05, weight: 0.85, least: 2.2,
                               gap: 0.7, fade: 0.8, pitch: 2, lines: 5, ball: 2.3), badge: nil)
    case 64:
        return document(size: size, page: page(10, 4), corner: 4, fold: 13, line: 1,
                        .small(height: 42, center: 34.5, staffY: 29.5, widen: 1.05, weight: 0.8,
                               gap: 0.8, fade: 1.2, pitch: 3, lines: 5, ball: 2.8), badge: nil)
    default:
        var p = pixels == 128 ? Placement.three(height: 270, center: 268, staffY: 214) : Placement(height: 270, center: 268, staffY: 214)
        if svg {
            p.clef.shadowSteps = 5
            p.clef.step = 24
        }
        return document(size: 512, page: CGRect(x: 88, y: 34, width: 336, height: 444), corner: 26, fold: 94, line: 2.2, p,
                        badge: (kind.label, kind.badge))
    }
}

/// The logo with the name, for the README
func banner() -> CGImage {
    bitmap(width: 1600, height: 440) { ctx in
        ctx.saveGState()
        let k = 340.0 / 824
        ctx.translateBy(x: 50 - 100 * k, y: 50 - 100 * k)
        ctx.scaleBy(x: k, y: k)
        paint(tile(size: 1024, inset: 100, rim: 4, Placement(height: 651, center: 556, staffY: 480)), in: ctx)
        ctx.restoreGState()
        func gradient(_ y: Double) -> Paint {
            .linear(Point(x: 0, y: y - 100), Point(x: 0, y: y), [(0, Color(0x285CB4)), (1, Color(0x0E2A64))])
        }
        let subtitle = text("DESIGNED FOR ENGRAVING", font: "HelveticaNeue-Medium", size: 38, tracking: 6, x: 452, y: 376)
        paint([
            .fill(text("MuseScore", font: "HelveticaNeue-Medium", size: 132, tracking: 0, x: 442, y: 152), gradient(152)),
            .fill(text("Engrave Improved", font: "HelveticaNeue-Medium", size: 132, tracking: 0, x: 442, y: 284), gradient(284)),
            .fill(CGPath(rect: CGRect(x: 452, y: 326, width: 1050, height: 3), transform: nil),
                  .linear(Point(x: 452, y: 0), Point(x: 1502, y: 0), [(0, Color(0xD9381E)), (1, Color(0xD9381E, 0))])),
            .fill(subtitle, .solid(Color(0x56709F))),
        ], in: ctx)
    }
}

// MARK: - The files

let sourceRoot = URL(fileURLWithPath: #filePath).deletingLastPathComponent().deletingLastPathComponent().deletingLastPathComponent()
let outputRoot = CommandLine.arguments.count > 1 ? URL(fileURLWithPath: CommandLine.arguments[1]) : sourceRoot

func write(_ data: Data, _ path: String) throws {
    let url = outputRoot.appendingPathComponent(path)
    try FileManager.default.createDirectory(at: url.deletingLastPathComponent(), withIntermediateDirectories: true)
    try data.write(to: url)
    print(path)
}

func write(_ string: String, _ path: String) throws { try write(Data(string.utf8), path) }

func writeIco(_ picture: (Int) -> Data, _ path: String) throws {
    func little(_ value: Int, _ bytes: Int) -> Data { Data((0..<bytes).map { UInt8((value >> (8 * $0)) & 255) }) }
    let sizes = [16, 24, 32, 48, 64, 128, 256]
    let pictures = sizes.map(picture)
    var header = little(0, 2) + little(1, 2) + little(sizes.count, 2)
    var offset = 6 + 16 * sizes.count
    for (size, data) in zip(sizes, pictures) {
        header += little(size % 256, 1) + little(size % 256, 1) + little(0, 2) + little(1, 2) + little(32, 2)
        header += little(data.count, 4) + little(offset, 4)
        offset += data.count
    }
    try write(pictures.reduce(header, +), path)
}

func writeIcns(from smallest: Int, _ picture: (Int) -> Data, _ path: String) throws {
    let temporary = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
    let iconset = temporary.appendingPathComponent("icon.iconset")
    try FileManager.default.createDirectory(at: iconset, withIntermediateDirectories: true)
    defer { try? FileManager.default.removeItem(at: temporary) }
    for size in [16, 32, 128, 256, 512] {
        for (pixels, suffix) in [(size, ""), (2 * size, "@2x")] where pixels >= smallest {
            try picture(pixels).write(to: iconset.appendingPathComponent("icon_\(size)x\(size)\(suffix).png"))
        }
    }
    let icns = temporary.appendingPathComponent("icon.icns")
    let iconutil = Process()
    iconutil.executableURL = URL(fileURLWithPath: "/usr/bin/iconutil")
    iconutil.arguments = ["-c", "icns", iconset.path, "-o", icns.path]
    try iconutil.run()
    iconutil.waitUntilExit()
    try write(Data(contentsOf: icns), path)
}

/// Replaces the badge and the name in the loading screen of the Default and Dorico skins; the rest of that file is drawn by hand.
func writeLoadingScreen(_ path: String) throws {
    var file = try String(contentsOf: sourceRoot.appendingPathComponent(path), encoding: .utf8)
    func replace(_ part: String, _ content: String) {
        guard let a = file.range(of: "<!-- \(part): tools/icons/make_icons.swift -->"), let b = file.range(of: "<!-- /\(part) -->") else {
            fatalError("no \(part) in \(path)")
        }
        file.replaceSubrange(a.upperBound..<b.lowerBound, with: "\n" + content + "\n  ")
    }
    var badge = SvgWriter(prefix: "badge")
    badge.add([.group(logo(size: 78, inset: 0, threeStrands: true), CGAffineTransform(translationX: 48, y: 58))])
    replace("badge", "  <defs>\n" + badge.defs.joined(separator: "\n") + "\n  </defs>\n" + badge.body.joined(separator: "\n"))
    var name = SvgWriter(prefix: "name")
    name.add([.fill(text("MuseScore Engrave Improved", font: "HelveticaNeue-Medium", size: 32, tracking: 0, x: 143.5, y: 102),
                    .solid(Color(0xF5F8FF, 0.96)))])
    replace("name", name.body.joined(separator: "\n"))
    try write(file, path)
}

/// The centre line for the loading panel, which draws the clef stroke by stroke
func writeStrokeData(_ path: String) throws {
    let license = try String(contentsOf: URL(fileURLWithPath: #filePath), encoding: .utf8).components(separatedBy: "*/")[0] + "*/\n"
    let first = clefStroke.point.firstIndex { $0.x >= 0 }!
    let last = clefStroke.point.count - 1
    let count = Int((Double(last - first) / 6).rounded())
    let samples = (0...count).map { first + (last - first) * $0 / count }
    func sample(_ i: Int) -> Int { samples.enumerated().min { abs($0.element - i) < abs($1.element - i) }!.offset }
    let rows = samples.map { i in
        String(format: "    { %.1ff, %.1ff, %.1ff, %.1ff },", clefStroke.point[i].x, clefStroke.point[i].y, clefStroke.half[i], clefStroke.line[i])
    }
    let style = ClefStyle()
    let covers = style.strands.map { place in
        let line = clefStroke.point.indices.map { clefStroke.point[$0] + clefStroke.normal[$0] * (clefStroke.half[$0] * place) }
        return "    { " + clefStroke.covers(line, gap: style.gap, fade: style.fade).map { c in
            "{ " + [c.start, c.from, c.to, c.end].map { String(sample($0)) }.joined(separator: ", ") + " }"
        }.joined(separator: ", ") + " },"
    }
    try write(license + """

    // Written by tools/icons/make_icons.swift, do not edit

    #pragma once

    namespace mu::appshell::rastrumclef {
    //! The centre line of the clef: x, y, distance from there to the outermost strands, thickness of a strand
    struct Sample {
        float x;
        float y;
        float half;
        float line;
    };

    //! Where a strand passes below a later part of the stroke: it fades from `start` to `from`, is hidden from there to `to`,
    //! and has emerged again at `end`. All of them are samples.
    struct Cover {
        int start;
        int from;
        int to;
        int end;
    };

    inline constexpr float TOP = \(clefTop)f;
    inline constexpr float HEIGHT = \(clefHeight)f;
    inline constexpr float CENTER = \(clefCenter)f;
    inline constexpr float STAFF_Y = \(staffHeight)f;
    inline constexpr float BALL_RADIUS = \(clefBallRadius)f;

    inline constexpr int STRANDS = \(style.strands.count);
    inline constexpr int G_LINE = \(style.gLine);
    inline constexpr int CROSSINGS = \(clefStroke.crossings.count);

    //! The samples at which the later part passes over
    inline constexpr int CROSSED_AT[CROSSINGS] = { \(clefStroke.crossings.map { String(sample($0.over)) }.joined(separator: ", ")) };

    inline constexpr Cover COVERS[STRANDS][CROSSINGS] = {
    \(covers.joined(separator: "\n"))
    };

    inline constexpr Sample SAMPLES[] = {
    \(rows.joined(separator: "\n"))
    };
    }

    """, path)
}

for size in [16, 24, 32, 48, 64, 96, 128, 256, 512, 1024, 2048] {
    try write(pngData(appIcon(size)), "share/icons/AppIcon/MS4_AppIcon_\(size)x\(size).png")
}
// macOS 26 and later put each app icon below 64 pixels from an .icns on a gray plate. Without them it reduces a larger one.
try writeIcns(from: 64, { pngData(appIcon($0)) }, "share/icons/AppIcon/MS4_AppIcon.icns")
try writeIco({ pngData(appIcon($0)) }, "share/icons/AppIcon/MS4_AppIcon.ico")

let documentKinds = [
    DocumentKind(folder: "MsczIcon", label: "SCORE", badge: [(0, Color(0x2F66C2)), (1, Color(0x12367C))]),
    DocumentKind(folder: "MscxIcon", label: "MSCX", badge: [(0, Color(0x4A6288)), (1, Color(0x24364F))]),
]
for kind in documentKinds {
    func picture(_ pixels: Int) -> Data {
        pngData(bitmap(documentIcon(kind, pixels), size: pixels < 128 ? Double(pixels) : 512, pixels: pixels))
    }
    let name = "share/icons/\(kind.folder)/MS4_\(kind.folder)"
    try write(SvgWriter.document(documentIcon(kind, 512, svg: true), size: 512, prefix: "p"), name + ".svg")
    try write(picture(512), name + "_512x512.png")
    try writeIcns(from: 16, picture, name + ".icns")
    try writeIco(picture, name + ".ico")
}

try write(pngData(banner()), "share/icons/musescore_logo_full.png")
try write(SvgWriter.document(logo(size: 392, inset: 8, threeStrands: false), size: 392, prefix: "p"), "src/appshell/qml/resources/mu_logo.svg")
try writeLoadingScreen("src/appshell/resources/LoadingScreen.svg")
try writeStrokeData("src/appshell/view/internal/splashscreen/rastrumclefdata.h")
