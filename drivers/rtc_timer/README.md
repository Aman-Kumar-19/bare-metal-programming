# RTC Timer Driver – PIC32CX

Periodic polling timer using the RTC in 32-bit counter mode, prescaler 1024.

## Usage
1. `RTC_Timer_Init(compare)`
2. `RTC_Timer_Start()`
3. Poll `RTC_Timer_Expired()`

The period depends on the RTC clock selected in `OSC32KCTRL`, which this driver does not change.

`APP_GetTick()` counts expiries seen by `RTC_Timer_Expired()`. It is not a millisecond counter unless the period is 1 ms.
