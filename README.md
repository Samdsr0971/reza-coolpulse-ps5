# CoolPulse by Samdsr0971

مانیتور دما و فن PS5 — یک ELF سبک برای کنسول کپی‌خور.

PS5 temperature + fan monitor payload for jailbroken consoles.

## چه کار می‌کند / What it does

- دمای CPU و SoC و SSD را از سنسورهای خود کنسول می‌خواند
  (`sceKernelGetCpuTemperature`, `sceKernelGetSocSensorTemperature`)
- درصد فن را می‌خواند (`sceKernelGetCurrentFanDuty`, raw 0..1024)
- هر ۱۰ ثانیه در `/data/CoolPulse/coolpulse.log` ثبت می‌کند
- هر یک دقیقه یک اعلان روی صفحه نشان می‌دهد
- اگر دما به ۸۵ درجه برسد هشدار می‌دهد
- فقط خواندنی است؛ هیچ تنظیم فنی را تغییر نمی‌دهد
- اجرای دوباره، نسخه قبلی را متوقف می‌کند تا فقط یکی فعال باشد

Read-only: it never changes fan settings. If a sensor is unavailable on
your model/firmware it shows `n/a` instead of a made-up number.

## اجرا / Usage

ELF را با Payload Manager یا elfldr اجرا کن (پورت 9021):

```
nc <PS5 IP> 9021 < CoolPulse.elf
```

## بیلد / Build

```
export PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk
make
```

Built with the open [ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk).
Not yet tested on the target console — sensor values on FW 13.60 are
unconfirmed until Reza runs it.
