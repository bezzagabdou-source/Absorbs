#import <UIKit/UIKit.h>

/**
 * شاشة التحكم في iOS: عصا يسرى + أزرار (تسديد مشحون، تمرير، مراوغة، تدخل، سرعة، تبديل).
 * الحالة تُقرأ من حلقة اللعبة كل إطار.
 */
@interface ControlsView : UIView

@property (nonatomic, assign) float moveX, moveY;      // -1..1
@property (nonatomic, assign) BOOL shoot;              // مضغوظ/معلّق بالسماحية
@property (nonatomic, assign) float power;             // 0..1
@property (nonatomic, assign) BOOL passBtn, skillBtn;  // لحظية — تُستهلك كل إطار
@property (nonatomic, assign) BOOL tackleBtn, sprintBtn;
@property (nonatomic, assign) BOOL switchPending;

@end
