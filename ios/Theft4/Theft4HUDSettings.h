#import <Foundation/Foundation.h>
#include "theft4_touch_layout.h"

@interface Theft4HUDSettings : NSObject <NSCopying>
+ (instancetype)loadSettings;
- (Theft4HUDProfile)profileForContext:(Theft4HUDContext)context;
- (void)setProfile:(Theft4HUDProfile)profile forContext:(Theft4HUDContext)context;
- (void)resetProfile:(Theft4HUDContext)context;
- (void)saveSettings;
@end

NSString *Theft4HUDContextTitle(Theft4HUDContext context);
NSString *Theft4HUDControlTitle(Theft4HUDContext context, Theft4TouchControl control);
