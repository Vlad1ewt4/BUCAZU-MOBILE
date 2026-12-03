// Analog math adapted from XeniOS touch_input_resolver.cc, copyright 2026 Ben
// Vanik. BSD-3-Clause; see bundled XeniOS-Touch-LICENSE.txt.
#import "Theft4TouchControls.h"
#import <QuartzCore/QuartzCore.h>
#include <math.h>
#include "theft4_touch_input.h"
#include "theft4_touch_layout.h"

typedef struct { const char *label; uint16_t button; } PadControl;
static const PadControl controls[Theft4TouchControlCount] = {
    [Theft4TouchBack] = {"Back", 0x20}, [Theft4TouchStart] = {"Pause", 0x10},
    [Theft4TouchLB] = {"LB", 0x100}, [Theft4TouchRB] = {"RB", 0x200},
    [Theft4TouchLT] = {"LT"}, [Theft4TouchRT] = {"RT"},
    [Theft4TouchY] = {"Y", 0x8000}, [Theft4TouchX] = {"X", 0x4000},
    [Theft4TouchB] = {"B", 0x2000}, [Theft4TouchA] = {"A", 0x1000},
    [Theft4TouchUp] = {"↑", 0x1}, [Theft4TouchDown] = {"↓", 0x2},
    [Theft4TouchLeft] = {"←", 0x4}, [Theft4TouchRight] = {"→", 0x8},
    [Theft4TouchL3] = {"L3", 0x40}, [Theft4TouchR3] = {"R3", 0x80},
};
static const NSInteger cameraCapture = -1;
static const CGFloat buttonReleaseMargin = 10;

static CGRect UIKitTouchRect(Theft4TouchRect rect, CGPoint origin) {
    return CGRectMake(origin.x + rect.x, origin.y + rect.y, rect.width, rect.height);
}

@interface Theft4TouchControls () {
    NSMutableArray<UILabel *> *_labels;
    NSMapTable<UITouch *, NSNumber *> *_captures;
    UITouch *_movementTouch, *_cameraTouch;
    UIView *_stickKnob;
    UIColor *_idleFill, *_pressedFill;
    uint32_t _pressedControls;
    theft4_touch_pad _pad;
    NSTimer *_lookTimer;
    CGPoint _lookDelta;
    CFTimeInterval _lastTick;
    CGRect _lastBounds;
    UIEdgeInsets _lastInsets;
    CGRect _stickOrigins;
    CGPoint _stickHome, _stickOrigin, _movementAnchor;
    CGFloat _touchMargin;
}
@end

@implementation Theft4TouchControls
- (instancetype)initWithFrame:(CGRect)frame {
    if ((self = [super initWithFrame:frame])) {
        self.multipleTouchEnabled = YES;
        self.hidden = YES;
        self.accessibilityIdentifier = @"game.touchControls";
        _captures = [NSMapTable strongToStrongObjectsMapTable];
        _labels = [NSMutableArray new];
        _idleFill = [UIColor colorWithWhite:.08 alpha:.62];
        _pressedFill = [UIColor colorWithRed:.13 green:.36 blue:.44 alpha:.90];
        for (NSInteger i = 0; i < Theft4TouchControlCount; ++i) {
            UILabel *label = [UILabel new];
            if (controls[i].label) label.text = [NSString stringWithUTF8String:controls[i].label];
            label.textAlignment = NSTextAlignmentCenter;
            label.font = [UIFont systemFontOfSize:15 weight:UIFontWeightSemibold];
            label.adjustsFontSizeToFitWidth = YES;
            label.textColor = UIColor.whiteColor;
            label.backgroundColor = _idleFill;
            label.layer.borderColor = [UIColor colorWithWhite:1 alpha:.5].CGColor;
            label.layer.borderWidth = 1;
            label.userInteractionEnabled = NO;
            [_labels addObject:label];
            [self addSubview:label];
        }
        _stickKnob = [UIView new];
        _stickKnob.userInteractionEnabled = NO;
        _stickKnob.backgroundColor = [UIColor colorWithWhite:.84 alpha:.70];
        [self addSubview:_stickKnob];
    }
    return self;
}
- (void)layoutSubviews {
    [super layoutSubviews];
    if (CGRectEqualToRect(_lastBounds, self.bounds) &&
        UIEdgeInsetsEqualToEdgeInsets(_lastInsets, self.safeAreaInsets)) return;
    [self releaseAllTouches];
    _lastBounds = self.bounds;
    _lastInsets = self.safeAreaInsets;
    CGRect area = UIEdgeInsetsInsetRect(self.bounds, self.safeAreaInsets);
    Theft4TouchLayout layout = theft4_touch_layout(area.size.width, area.size.height);
    for (NSInteger i = 0; i < Theft4TouchControlCount; ++i) {
        CGRect frame = UIKitTouchRect(layout.controls[i], area.origin);
        UILabel *label = _labels[i];
        label.frame = frame;
        BOOL round = i == Theft4TouchMove || (i >= Theft4TouchY && i <= Theft4TouchA);
        label.layer.cornerRadius = CGRectGetHeight(frame) * (round ? .5 : .29);
        label.font = [UIFont systemFontOfSize:MAX(1, MIN(16, CGRectGetHeight(frame) * .38))
                                        weight:UIFontWeightSemibold];
    }
    _stickOrigins = UIKitTouchRect(layout.stickOrigins, area.origin);
    _touchMargin = layout.touchMargin;
    _stickHome = _labels[Theft4TouchMove].center;
    _stickOrigin = _stickHome;
    CGFloat diameter = layout.controls[Theft4TouchMove].width * .38;
    _stickKnob.bounds = CGRectMake(0, 0, diameter, diameter);
    _stickKnob.layer.cornerRadius = diameter / 2;
    _stickKnob.center = _stickHome;
}
- (void)setActive:(BOOL)active {
    if (_active == active) return;
    _active = active;
    self.hidden = !active;
    [self releaseAllTouches];
}

- (void)stopLookSampling {
    [_lookTimer invalidate];
    _lookTimer = nil;
    _lookDelta = CGPointZero;
    _pad.rx = _pad.ry = 0;
}

- (void)startLookSampling {
    if (_lookTimer || CGPointEqualToPoint(_lookDelta, CGPointZero)) return;
    _lastTick = CACurrentMediaTime();
    __weak Theft4TouchControls *weakSelf = self;
    _lookTimer = [NSTimer timerWithTimeInterval:1.0 / 60.0 repeats:YES
        block:^(NSTimer *timer) { [weakSelf publishCamera]; }];
    [NSRunLoop.mainRunLoop addTimer:_lookTimer forMode:NSRunLoopCommonModes];
}

- (void)releaseAllTouches {
    [_captures removeAllObjects];
    _movementTouch = nil;
    _cameraTouch = nil;
    [self stopLookSampling];
    _pad = (theft4_touch_pad){0};
    theft4_touch_reset();
    _stickOrigin = _stickHome;
    _labels[Theft4TouchMove].center = _stickHome;
    _stickKnob.center = _stickHome;
    [self setPressedControlsMask:0];
}

- (NSInteger)buttonAtPoint:(CGPoint)point {
    NSInteger nearest = cameraCapture;
    CGFloat bestDistance = CGFLOAT_MAX;
    for (NSInteger i = Theft4TouchBack; i < Theft4TouchControlCount; ++i) {
        CGRect frame = _labels[i].frame;
        if (CGRectContainsPoint(frame, point)) return i;
        if (!CGRectContainsPoint(CGRectInset(frame, -_touchMargin, -_touchMargin), point)) continue;
        CGFloat dx = point.x - CGRectGetMidX(frame), dy = point.y - CGRectGetMidY(frame);
        CGFloat distance = dx * dx + dy * dy;
        if (distance < bestDistance) {
            nearest = i;
            bestDistance = distance;
        }
    }
    return nearest;
}

- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (!_active) return;
    for (UITouch *touch in touches) {
        CGPoint p = [touch locationInView:self];
        NSInteger capture = [self buttonAtPoint:p];
        if (capture == cameraCapture) {
            CGFloat radius = _labels[Theft4TouchMove].bounds.size.width * .5;
            if (CGRectContainsPoint(CGRectInset(_stickOrigins, -radius, -radius), p)) {
                if (_movementTouch) continue;
                _movementTouch = touch;
                _movementAnchor = p;
                _stickOrigin = CGPointMake(MAX(CGRectGetMinX(_stickOrigins), MIN(CGRectGetMaxX(_stickOrigins), p.x)),
                                           MAX(CGRectGetMinY(_stickOrigins), MIN(CGRectGetMaxY(_stickOrigins), p.y)));
                _labels[Theft4TouchMove].center = _stickOrigin;
                capture = Theft4TouchMove;
            } else {
                if (_cameraTouch) continue;
                _cameraTouch = touch;
            }
        }
        [_captures setObject:@(capture) forKey:touch];
    }
    [self publishButtonsAndMovement];
}
- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (!_active) return;
    BOOL movedPad = NO;
    for (UITouch *touch in touches) {
        NSNumber *capture = [_captures objectForKey:touch];
        if (!capture) continue;
        if (capture.integerValue == cameraCapture) {
            CGPoint p = [touch locationInView:self], previous = [touch previousLocationInView:self];
            _lookDelta.x += p.x - previous.x;
            _lookDelta.y += p.y - previous.y;
        } else {
            movedPad = YES;
        }
    }
    if (movedPad) [self publishButtonsAndMovement];
    [self startLookSampling];
}
- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (!_active) return;
    for (UITouch *touch in touches) {
        if (touch == _cameraTouch) {
            _cameraTouch = nil;
            [self stopLookSampling];
        }
        if (touch == _movementTouch) {
            _movementTouch = nil;
            _stickOrigin = _stickHome;
            _labels[Theft4TouchMove].center = _stickHome;
        }
        [_captures removeObjectForKey:touch];
    }
    [self publishButtonsAndMovement];
}
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self touchesEnded:touches withEvent:event];
}
- (void)setPressedControlsMask:(uint32_t)pressed {
    uint32_t changed = _pressedControls ^ pressed;
    for (NSInteger i = 0; changed != 0 && i < Theft4TouchControlCount; ++i) {
        uint32_t bit = 1u << i;
        if (changed & bit) {
            _labels[i].backgroundColor = (pressed & bit) ? _pressedFill : _idleFill;
            changed &= ~bit;
        }
    }
    _pressedControls = pressed;
}

- (void)publishButtonsAndMovement {
    theft4_touch_pad state = {.rx = _pad.rx, .ry = _pad.ry};
    CGPoint stickPosition = _stickOrigin;
    uint32_t pressed = 0;
    CGFloat releaseMargin = MAX(buttonReleaseMargin, _touchMargin);
    for (UITouch *touch in _captures) {
        NSInteger i = [[_captures objectForKey:touch] integerValue];
        if (i < 0) continue;
        CGPoint p = [touch locationInView:self];
        if (i == Theft4TouchMove) {
            CGFloat radius = MAX(1, _labels[Theft4TouchMove].bounds.size.width * .48);
            CGFloat x = (p.x - _movementAnchor.x) / radius;
            CGFloat y = (_movementAnchor.y - p.y) / radius;
            CGFloat magnitude = hypot(x, y);
            CGFloat strength = MIN(1, MAX(0, (magnitude - .14) / .86));
            if (magnitude > 0) { x = x / magnitude * strength; y = y / magnitude * strength; }
            state.lx = (int16_t)lround(x * 32767);
            state.ly = (int16_t)lround(y * 32767);
            stickPosition = CGPointMake(_stickOrigin.x + x * radius * .65, _stickOrigin.y - y * radius * .65);
            pressed |= 1u << Theft4TouchMove;
        } else if (CGRectContainsPoint(CGRectInset(_labels[i].frame, -releaseMargin, -releaseMargin), p)) {
            state.buttons |= controls[i].button;
            if (i == Theft4TouchLT) state.left_trigger = 255;
            if (i == Theft4TouchRT) state.right_trigger = 255;
            pressed |= 1u << i;
        }
    }
    if (!CGPointEqualToPoint(_stickKnob.center, stickPosition)) _stickKnob.center = stickPosition;
    [self setPressedControlsMask:pressed];
    _pad = state;
    theft4_touch_store(_pad);
}
- (void)publishCamera {
    if (CGPointEqualToPoint(_lookDelta, CGPointZero)) {
        [self stopLookSampling];
        theft4_touch_store(_pad);
        return;
    }
    CFTimeInterval now = CACurrentMediaTime();
    double elapsed = MAX(1.0 / 240.0, now - _lastTick);
    _lastTick = now;
    // Normalize swipe distance to a 60 Hz sample, independent of touch delivery.
    double scale = 1.0 / (18.0 * elapsed * 60.0);
    _pad.rx = (int16_t)lround(MAX(-1, MIN(1, _lookDelta.x * scale)) * 32767);
    _pad.ry = (int16_t)lround(MAX(-1, MIN(1, -_lookDelta.y * scale)) * 32767);
    _lookDelta = CGPointZero;
    theft4_touch_store(_pad);
}
- (void)dealloc { [_lookTimer invalidate]; }
@end
