# ExcelCulator - Implementation Details

## نکات پیاده‌سازی

### ساختمان داده‌ها

#### 1. Stack (پشته)
- پیاده‌سازی با استفاده از لیست پیوندی
- عملیات: push, pop, top, isEmpty
- استفاده در تبدیل Infix به Postfix و ارزیابی عبارات

#### 2. Queue (صف)
- پیاده‌سازی با استفاده از لیست پیوندی
- عملیات: enqueue, dequeue, front, isEmpty
- استفاده در مدیریت ترتیب محاسبات و وابستگی‌ها

#### 3. Array (آرایه دوبعدی)
- پیاده‌سازی با Cell**
- دسترسی O(1) به سلول‌ها

### کلاس‌های اصلی

#### Cell
- نگهداری اطلاعات سلول شامل:
  - محتوای خام (rawContent)
  - مقدار عددی (numericValue)
  - مقدار متنی (stringValue)
  - نوع داده (CellType: EMPTY, NUMBER, STRING, FORMULA)
  - خطا (ErrorType و errorMessage)
  - وابستگی‌ها (dependencies و dependents)

#### FormulaEvaluator
- تبدیل Infix به Postfix با استفاده از Shunting-Yard Algorithm
- ارزیابی Postfix با استفاده از Stack
- پشتیبانی از:
  - عملگرهای پایه: +, -, *, /, ^, !
  - ثابت‌های ریاضی: PI, EN
  - توابع ریاضی: SIN, COS, TAN, LOG, SQRT
  - توابع تجمعی: SUM, AVG
  - ارجاع به سلول‌ها

#### Spreadsheet
- مدیریت گرید و سلول‌ها
- مدیریت وابستگی‌ها و محاسبات زنجیرهای
- تشخیص وابستگی دورانی
- پشتیبانی از Undo
- AutoFill

### الگوریتم‌های کلیدی

#### 1. تبدیل Infix به Postfix
```
برای هر token:
  - اگر عدد/سلول/ثابت: به خروجی اضافه کن
  - اگر عملگر: بر اساس اولویت از stack بردار و سپس push کن
  - اگر پرانتز باز: push کن
  - اگر پرانتز بسته: تا پرانتز باز pop کن
```

#### 2. تشخیص وابستگی دورانی
```cpp
bool detectCircularDependency(startCell, targetCell, visited):
    if targetCell in visited:
        return true

    visited.add(targetCell)

    for dep in targetCell.dependencies:
        if dep == startCell:
            return true
        if detectCircularDependency(startCell, dep, visited):
            return true

    return false
```

#### 3. محاسبه مجدد وابستگی‌ها
```cpp
recalculateDependents(address):
    queue = empty
    queue.enqueue(all dependents of address)

    while queue not empty:
        current = queue.dequeue()
        if current has error dependency:
            propagate error
        else:
            recalculate current
        queue.enqueue(all dependents of current)
```

### مدیریت خطا

1. **خطاهای ورودی**: Mismatched Parentheses, Invalid Expression
2. **خطاهای محاسباتی**: Division by Zero, Invalid Argument for Functions
3. **خطاهای وابستگی**: Circular Dependency, Bad Reference
4. **خطاهای مقداری**: Value Error (استفاده از متن در عملیات ریاضی)

### پیچیدگی زمانی

- **setCell**: O(D) که D تعداد سلول‌های وابسته است
- **evaluate**: O(T) که T تعداد توکن‌ها در فرمول است
- **detectCircularDependency**: O(N) که N تعداد سلول‌های در زنجیره وابستگی است
- **display**: O(R × C)

### بهینه‌سازی‌ها

1. **Cache مقادیر**: مقادیر محاسبه شده در سلول ذخیره می‌شوند
2. **محاسبه تنبل**: فقط سلول‌های وابسته مجدداً محاسبه می‌شوند
3. **دسترسی سریع**: استفاده از آرایه دوبعدی برای دسترسی O(1)
4. **مدیریت وابستگی**: نگهداری لیست dependents برای هر سلول

### قابلیت‌های امتیازی پیاده‌سازی شده

1. **توابع ریاضی**: SIN, COS, TAN, LOG, SQRT
2. **توابع تجمعی**: SUM, AVG با پشتیبانی از range
3. **Undo**: با استفاده از history stack
4. **توان و فاکتوریل**: عملگرهای ^ و !
