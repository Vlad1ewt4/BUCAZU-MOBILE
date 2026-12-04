#import "Theft4HUDSettings.h"
#include <string.h>

static NSString *const settingsKey = @"Theft4TouchHUDV1";

@implementation Theft4HUDSettings {
    Theft4HUDProfile _profiles[Theft4HUDContextCount];
}

- (instancetype)init {
    if ((self = [super init])) {
        for (int i = 0; i < Theft4HUDContextCount; ++i) [self resetProfile:(Theft4HUDContext)i];
    }
    return self;
}

static double Number(id value, double minimum, double maximum, double fallback) {
    if (![value isKindOfClass:NSNumber.class]) return fallback;
    return theft4_hud_limit([value doubleValue], minimum, maximum, fallback);
}

+ (instancetype)loadSettings {
    Theft4HUDSettings *settings = [self new];
    NSArray *saved = [NSUserDefaults.standardUserDefaults arrayForKey:settingsKey];
    for (NSUInteger i = 0; i < MIN(saved.count, (NSUInteger)Theft4HUDContextCount); ++i) {
        if (![saved[i] isKindOfClass:NSDictionary.class]) continue;
        NSDictionary *entry = saved[i];
        Theft4HUDProfile profile = settings->_profiles[i];
        profile.camera = Number(entry[@"camera"], .4, 2.4, 1);
        profile.movement = Number(entry[@"movement"], .5, 2, 1);
        profile.opacity = Number(entry[@"opacity"], .35, 1, 1);
        if ([entry[@"controls"] isKindOfClass:NSArray.class]) {
            NSArray *rows = entry[@"controls"];
            for (NSUInteger j = 0; j < MIN(rows.count, (NSUInteger)Theft4TouchControlCount); ++j) {
                if (![rows[j] isKindOfClass:NSArray.class]) continue;
                NSArray *values = rows[j];
                if (values.count == 0) continue;
                Theft4HUDPlacement placement = {.scale = Number(values[0], .65, 1.6, 1)};
                if (values.count == 3) {
                    placement.x = Number(values[1], 0, 1, -1);
                    placement.y = Number(values[2], 0, 1, -1);
                    placement.positioned = placement.x >= 0 && placement.y >= 0;
                }
                profile.controls[j] = placement;
            }
        }
        settings->_profiles[i] = profile;
    }
    return settings;
}

- (id)copyWithZone:(NSZone *)zone {
    Theft4HUDSettings *copy = [[[self class] allocWithZone:zone] init];
    memcpy(copy->_profiles, _profiles, sizeof(_profiles));
    return copy;
}

- (Theft4HUDProfile)profileForContext:(Theft4HUDContext)context { return _profiles[context]; }
- (void)setProfile:(Theft4HUDProfile)profile forContext:(Theft4HUDContext)context { _profiles[context] = profile; }

- (void)resetProfile:(Theft4HUDContext)context {
    Theft4HUDProfile profile = {.camera = 1, .movement = 1, .opacity = 1};
    for (int i = 0; i < Theft4TouchControlCount; ++i) profile.controls[i].scale = 1;
    _profiles[context] = profile;
}

- (void)saveSettings {
    NSMutableArray *profiles = [NSMutableArray arrayWithCapacity:Theft4HUDContextCount];
    for (int i = 0; i < Theft4HUDContextCount; ++i) {
        const Theft4HUDProfile *profile = &_profiles[i];
        NSMutableArray *rows = [NSMutableArray arrayWithCapacity:Theft4TouchControlCount];
        for (int j = 0; j < Theft4TouchControlCount; ++j) {
            Theft4HUDPlacement p = profile->controls[j];
            [rows addObject:p.positioned ? @[@(p.scale), @(p.x), @(p.y)] : @[@(p.scale)]];
        }
        [profiles addObject:@{@"camera": @(profile->camera), @"movement": @(profile->movement),
                              @"opacity": @(profile->opacity), @"controls": rows}];
    }
    [NSUserDefaults.standardUserDefaults setObject:profiles forKey:settingsKey];
}
@end

NSString *Theft4HUDContextTitle(Theft4HUDContext context) {
    switch (context) {
        case Theft4HUDVehicle: return @"Vehicle";
        case Theft4HUDPhone: return @"Phone";
        case Theft4HUDMenu: return @"Menu";
        default: return @"On foot";
    }
}

NSString *Theft4HUDControlTitle(Theft4HUDContext context, Theft4TouchControl control) {
    static NSString *const titles[Theft4TouchControlCount] = {
        [Theft4TouchMove] = @"Stick", [Theft4TouchBack] = @"Back", [Theft4TouchStart] = @"Pause",
        [Theft4TouchLB] = @"LB", [Theft4TouchRB] = @"RB", [Theft4TouchLT] = @"LT", [Theft4TouchRT] = @"RT",
        [Theft4TouchY] = @"Y", [Theft4TouchX] = @"X", [Theft4TouchB] = @"B", [Theft4TouchA] = @"A",
        [Theft4TouchUp] = @"↑", [Theft4TouchDown] = @"↓", [Theft4TouchLeft] = @"←", [Theft4TouchRight] = @"→",
        [Theft4TouchL3] = @"L3", [Theft4TouchR3] = @"R3",
    };
    if (context == Theft4HUDOnFoot) {
        if (control == Theft4TouchLT) return @"LT · Aim";
        if (control == Theft4TouchRT) return @"RT · Fire";
        if (control == Theft4TouchY) return @"Y\nEnter";
        if (control == Theft4TouchA) return @"A\nRun";
    }
    if (context == Theft4HUDVehicle && control == Theft4TouchY) return @"Y\nExit";
    if (context == Theft4HUDMenu) {
        if (control == Theft4TouchA) return @"A\nSelect";
        if (control == Theft4TouchB) return @"B\nBack";
    }
    return titles[control];
}
