/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited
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

#include "splashmotion.h"

#include <algorithm>
#include <cmath>
#include <functional>

#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QWindow>

#include <AppKit/AppKit.h>
#include <QuartzCore/QuartzCore.h>

using namespace mu::appshell;

static constexpr double DELAY = 0.08;               // s
static constexpr double DRAWING_TIME = 1.2;         // s
static constexpr double BALL_BEGIN = 0.88;          // the stroke is complete, its ink flows together in the ball
static constexpr int KEY_FRAMES = 120;
static constexpr double HALF_CROSSING = 14.0;       // stations from where the pen meets an earlier part to its middle
static constexpr double BAR_TIME = 1.1;             // s, for one way

static double smooth(double x)
{
    const double t = std::clamp(x, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

static CGRect cgRect(const QRectF& r)
{
    return CGRectMake(r.x(), r.y(), r.width(), r.height());
}

static id colorIn(NSColorSpace* space, const QColor& c)
{
    const CGFloat components[] = { c.redF(), c.greenF(), c.blueF(), c.alphaF() };
    return static_cast<id>([NSColor colorWithColorSpace:space components:components count:4].CGColor);
}

//! `value`: for the time 0...1
static void animate(CALayer* layer, NSString* key, const std::function<id(double)>& value)
{
    NSMutableArray* values = [NSMutableArray arrayWithCapacity:KEY_FRAMES + 1];
    for (int i = 0; i <= KEY_FRAMES; ++i) {
        [values addObject:value(static_cast<double>(i) / KEY_FRAMES)];
    }
    CAKeyframeAnimation* animation = [CAKeyframeAnimation animationWithKeyPath:key];
    animation.values = values;
    animation.duration = DRAWING_TIME;
    animation.beginTime = CACurrentMediaTime() + DELAY;
    animation.fillMode = kCAFillModeBackwards;
    [layer addAnimation:animation forKey:key];
    [layer setValue:values.lastObject forKeyPath:key];
}

bool SplashMotion::isAvailable()
{
    return QGuiApplication::platformName() == QLatin1String("cocoa");
}

void SplashMotion::present(QWindow* window, qreal cornerRadius)
{
    if (!isAvailable()) {
        return;
    }

    @autoreleasepool {
        NSWindow* nsWindow = reinterpret_cast<NSView*>(window->winId()).window;
        if (cornerRadius > 0.0) {
            // Liquid Glass has a halo around its round corners. Without the clip it makes the window a rectangle for the system,
            // which then draws the outline of the window beside the corners.
            NSView* frame = nsWindow.contentView.superview;
            frame.wantsLayer = YES;
            frame.layer.cornerRadius = cornerRadius;
            frame.layer.masksToBounds = YES;
        }
        [CATransaction flush];
        [nsWindow invalidateShadow];
        [CATransaction flush];
    }
}

SplashMotion::SplashMotion(QWindow* window, const RastrumClef& clef, const Bar& bar)
{
    @autoreleasepool {
        NSView* parent = reinterpret_cast<NSView*>(window->winId());
        NSView* view = [[NSView alloc] initWithFrame:parent.bounds];
        m_view = view;

        [CATransaction begin];
        [CATransaction setDisableActions:YES];

        view.layer = [CALayer layer];
        view.wantsLayer = YES;
        [parent addSubview:view];

        // As in Qt, y goes down in here, whichever way it goes in the layers above
        CALayer* root = [CALayer layer];
        root.frame = view.bounds;
        root.geometryFlipped = !view.layer.contentsAreFlipped;
        [view.layer addSublayer:root];

        // Qt takes all colors as those of the window, without a conversion
        NSColorSpace* colorSpace = parent.window.colorSpace;
        if (colorSpace.numberOfColorComponents != 3) {
            colorSpace = [NSColorSpace sRGBColorSpace];
        }

        const qreal ratio = window->devicePixelRatio();
        const QRectF region = clef.bounds().toAlignedRect();
        auto picture = [&](const std::function<void(QPainter*)>& paint) {
            QImage image((region.size() * ratio).toSize(), QImage::Format_ARGB32_Premultiplied);
            image.setDevicePixelRatio(ratio);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            painter.translate(-region.topLeft());
            paint(&painter);
            painter.end();

            CALayer* layer = [CALayer layer];
            layer.frame = CGRectMake(0, 0, region.width(), region.height());
            layer.contentsScale = ratio;
            CGImageRef untagged = image.toCGImage();
            CGImageRef contents = CGImageCreateCopyWithColorSpace(untagged, colorSpace.CGColorSpace);
            layer.contents = static_cast<id>(contents);
            CGImageRelease(contents);
            CGImageRelease(untagged);
            return layer;
        };

        const std::vector<RastrumClef::Section>& sections = clef.sections();
        const std::vector<RastrumClef::Crossing> crossings = clef.crossings();
        const int begin = sections.front().first;
        const int last = sections.back().second;
        auto head = [&](double time) { return begin + (last - begin) * smooth(time / BALL_BEGIN); };
        auto ball = [&](double time) { return smooth((time - BALL_BEGIN) / (1.0 - BALL_BEGIN)); };

        // Each section appears along a mask which follows the pen
        for (int i = 0; i < static_cast<int>(sections.size()); ++i) {
            const auto [from, to] = sections[i];
            const int end = std::min(to + clef.shadowLength(), last);

            CALayer* layer = [CALayer layer];
            layer.frame = cgRect(region);
            [layer addSublayer:picture([&](QPainter* painter) { clef.paintSection(painter, i); })];
            for (int c = 0; c < static_cast<int>(crossings.size()); ++c) {
                if (crossings[c].under != i) {
                    continue;
                }
                CALayer* interruption = picture([&](QPainter* painter) { clef.paintInterruption(painter, c); });
                const double over = crossings[c].over;
                animate(interruption, @"opacity", [&](double time) {
                    return @(1.0 - smooth((head(time) - over + HALF_CROSSING) / (2.0 * HALF_CROSSING)));
                });
                [layer addSublayer:interruption];
            }

            CGMutablePathRef path = CGPathCreateMutable();
            for (int k = from - 1; k <= end; ++k) {
                const QPointF p = clef.center(k) - region.topLeft();
                if (k == from - 1) {
                    CGPathMoveToPoint(path, nullptr, p.x(), p.y());
                } else {
                    CGPathAddLineToPoint(path, nullptr, p.x(), p.y());
                }
            }
            CAShapeLayer* mask = [CAShapeLayer layer];
            mask.frame = CGRectMake(0, 0, region.width(), region.height());
            mask.path = path;
            mask.fillColor = nil;
            mask.strokeColor = NSColor.blackColor.CGColor;
            mask.lineWidth = clef.width();
            mask.contentsScale = ratio;
            CGPathRelease(path);
            const double first = from - 1;
            const double length = end - first;
            animate(mask, @"strokeEnd", [&](double time) { return @(std::clamp((head(time) - first) / length, 0.0, 1.0)); });
            layer.mask = mask;
            [root addSublayer:layer];
        }

        // The ink stands in a drop at the end of each strand, until it flows together in the ball
        for (int n = 0; n < clef.strandCount(); ++n) {
            const qreal radius = std::max(clef.strandWidth(n, last) * 0.95, 1.2);
            CALayer* drop = [CALayer layer];
            drop.bounds = CGRectMake(0, 0, 2 * radius, 2 * radius);
            drop.cornerRadius = radius;
            animate(drop, @"position", [&](double time) {
                const QPointF p = clef.strandCenter(n, head(time));
                return [NSValue valueWithPoint:NSMakePoint(p.x(), p.y())];
            });
            animate(drop, @"backgroundColor", [&](double time) {
                return colorIn(colorSpace, clef.strandColor(n, head(time)));
            });
            animate(drop, @"opacity", [&](double time) { return @(1.0 - ball(time)); });
            [root addSublayer:drop];
        }

        CALayer* end = [CALayer layer];
        end.bounds = CGRectMake(0, 0, 2 * clef.ballRadius(), 2 * clef.ballRadius());
        end.position = CGPointMake(clef.ballCenter().x(), clef.ballCenter().y());
        end.cornerRadius = clef.ballRadius();
        end.backgroundColor = static_cast<CGColorRef>(colorIn(colorSpace, clef.ballColor()));
        animate(end, @"transform.scale", [&](double time) { return @(ball(time)); });
        [root addSublayer:end];

        if (bar.length > 0.0) {
            CALayer* segment = [CALayer layer];
            segment.bounds = CGRectMake(0, 0, bar.length, bar.track.height());
            segment.cornerRadius = bar.track.height() / 2;
            segment.backgroundColor = static_cast<CGColorRef>(colorIn(colorSpace, bar.color));
            const CGFloat left = bar.track.left() + bar.length / 2;
            segment.position = CGPointMake(left, bar.track.center().y());
            CABasicAnimation* travel = [CABasicAnimation animationWithKeyPath:@"position.x"];
            travel.fromValue = @(left);
            travel.toValue = @(bar.track.right() - bar.length / 2);
            travel.duration = BAR_TIME;
            travel.autoreverses = YES;
            travel.repeatCount = HUGE_VALF;
            travel.timingFunction = [CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseInEaseOut];
            [segment addAnimation:travel forKey:@"travel"];
            [root addSublayer:segment];
        }

        [CATransaction commit];
    }
}

SplashMotion::~SplashMotion()
{
    NSView* view = static_cast<NSView*>(m_view);
    [view removeFromSuperview];
    [view release];
}
