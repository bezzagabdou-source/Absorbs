# REDER BALL — نسخة iOS (IPA)

هذا المجلد يحوي جسر iOS بنفس محرك **C++** المستخدم في أندرويد.

## البناء (يتطلب macOS + Xcode)

1. أنشئ مشروع **iOS App** في Xcode (Objective-C++ أو Swift مع Bridging Header).
2. أضِف الملفات:
   - `ios/RederBallEngine.mm` (الجسر)
   - `../engine/src/*.cpp` + `../engine/include/` (المحرك)
   - اضبط **Header Search Paths** إلى: `../engine/include`
3. للمشاهدات استخدم `MTKView` أو `GLKView` بنفس شرح الرسوم (OpenGL ES 2.0 / Metal).
4. للتصدير: **Product → Archive → Distribute App → Export IPA**.

> ملاحظة: بناء IPA يتطلب حاسوب Mac بحساب مطوّر Apple (App Store Connect).
