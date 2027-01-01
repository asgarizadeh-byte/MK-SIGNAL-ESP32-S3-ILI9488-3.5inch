#!/usr/bin/env python3
"""Generate shaped Persian UI labels from the central language dictionary."""
import argparse
from pathlib import Path
import json
from PIL import features
from fontTools.ttLib import TTFont
import unicodedata
from generate_rf_hunter_persian import shaped_bitmap, pack, fnv1a

TRANSLATIONS = [
  [
    "More",
    "بیشتر"
  ],
  [
    "Settings",
    "تنظیمات"
  ],
  [
    "Tools",
    "ابزارها"
  ],
  [
    "About",
    "درباره"
  ],
  [
    "WiFi",
    "وای‌فای"
  ],
  [
    "Bluetooth",
    "بلوتوث"
  ],
  [
    "2.4GHz",
    "۲٫۴ گیگاهرتز"
  ],
  [
    "SubGHz",
    "زیر گیگاهرتز"
  ],
  [
    "RFID/NFC",
    "RFID/NFC"
  ],
  [
    "GPS",
    "GPS"
  ],
  [
    "Back",
    "بازگشت"
  ],
  [
    "Save",
    "ذخیره"
  ],
  [
    "Saved",
    "ذخیره شد"
  ],
  [
    "No changes",
    "بدون تغییر"
  ],
  [
    "Save FAILED",
    "خطای ذخیره"
  ],
  [
    "Exit",
    "خروج"
  ],
  [
    "Start",
    "شروع"
  ],
  [
    "Stop",
    "توقف"
  ],
  [
    "Enabled",
    "فعال"
  ],
  [
    "Disabled",
    "غیرفعال"
  ],
  [
    "Toggle",
    "تغییر وضعیت"
  ],
  [
    "Main Menu",
    "منوی اصلی"
  ],
  [
    "Back to Main Menu",
    "بازگشت به منو"
  ],
  [
    "Next Page",
    "صفحه بعد"
  ],
  [
    "Prev Page",
    "صفحه قبل"
  ],
  [
    "Packet Monitor",
    "پایش بسته"
  ],
  [
    "Beacon Spammer",
    "Beacon Spammer"
  ],
  [
    "WiFi Deauther",
    "WiFi Deauther"
  ],
  [
    "Probe Request Flood",
    "Probe Request Flood"
  ],
  [
    "Deauth Detector",
    "تشخیص قطع اتصال"
  ],
  [
    "WiFi Scanner",
    "اسکن وای‌فای"
  ],
  [
    "Captive Portal",
    "Captive Portal"
  ],
  [
    "Hidden SSID Revealer",
    "نمایش شبکه مخفی"
  ],
  [
    "WPS Scanner",
    "اسکن WPS"
  ],
  [
    "ARP Scanner",
    "اسکن ARP"
  ],
  [
    "Karma Attack",
    "Karma Attack"
  ],
  [
    "BLE Jammer",
    "BLE Jammer"
  ],
  [
    "BLE Spoofer",
    "BLE Spoofer"
  ],
  [
    "Sour Apple",
    "Sour Apple"
  ],
  [
    "BLE Spam All",
    "BLE Spam All"
  ],
  [
    "Apple Juice",
    "Apple Juice"
  ],
  [
    "AirTag Spoofer",
    "AirTag Spoofer"
  ],
  [
    "AirTag Sniffer",
    "پایش ایرتگ"
  ],
  [
    "FindMy Attacks",
    "FindMy Attacks"
  ],
  [
    "Sniffer",
    "شنودگر"
  ],
  [
    "BLE Scanner",
    "اسکن بلوتوث"
  ],
  [
    "BLE Rubber Ducky",
    "BLE Rubber Ducky"
  ],
  [
    "Skimmer Detect",
    "تشخیص اسکیمر"
  ],
  [
    "Scanner",
    "اسکنر"
  ],
  [
    "Proto Kill",
    "Proto Kill"
  ],
  [
    "ESB Sniffer",
    "پایش ESB"
  ],
  [
    "ESB Replay",
    "ESB Replay"
  ],
  [
    "MouseJack Scan",
    "MouseJack Scan"
  ],
  [
    "MouseJack Inject",
    "MouseJack Inject"
  ],
  [
    "Replay Attack",
    "Replay Attack"
  ],
  [
    "De Bruijn / Brute",
    "De Bruijn / Brute"
  ],
  [
    "SubGHz Jammer",
    "SubGHz Jammer"
  ],
  [
    "Jamming Detector",
    "تشخیص تداخل"
  ],
  [
    "Saved Profile",
    "پروفایل ذخیره"
  ],
  [
    "Saved Profiles",
    "پروفایل‌های ذخیره"
  ],
  [
    "Serial Monitor",
    "پایش سریال"
  ],
  [
    "Touch Calibrate",
    "کالیبراسیون تاچ"
  ],
  [
    "SD File Manager",
    "مدیریت فایل SD"
  ],
  [
    "NRF Tuning",
    "تنظیم NRF"
  ],
  [
    "PIN Device Lock",
    "قفل رمزی دستگاه"
  ],
  [
    "IR Remote",
    "کنترل مادون‌قرمز"
  ],
  [
    "Games",
    "بازی‌ها"
  ],
  [
    "Snake",
    "مار"
  ],
  [
    "Pong",
    "پینگ‌پنگ"
  ],
  [
    "Tetris",
    "تتریس"
  ],
  [
    "Breakout",
    "آجرشکن"
  ],
  [
    "Space Invaders",
    "مهاجمان فضایی"
  ],
  [
    "Missile Command",
    "Missile Command"
  ],
  [
    "Connect Four",
    "چهار در یک ردیف"
  ],
  [
    "Blackjack",
    "بلک‌جک"
  ],
  [
    "Five Card Draw",
    "پوکر پنج کارتی"
  ],
  [
    "8 Ball Pool",
    "بیلیارد هشت توپ"
  ],
  [
    "Score:",
    "امتیاز:"
  ],
  [
    "GAME OVER",
    "پایان بازی"
  ],
  [
    "Card Reader",
    "کارت‌خوان"
  ],
  [
    "Card Clone",
    "Card Clone"
  ],
  [
    "Erase",
    "پاک کردن"
  ],
  [
    "Dump",
    "تخلیه داده"
  ],
  [
    "Decode Access",
    "Decode Access"
  ],
  [
    "Jam Reader",
    "Jam Reader"
  ],
  [
    "Tag Disrupt",
    "Tag Disrupt"
  ],
  [
    "Disrupt Emulate",
    "Disrupt Emulate"
  ],
  [
    "Wardriver",
    "Wardriver"
  ],
  [
    "Satellite Scanner",
    "اسکن ماهواره"
  ],
  [
    "Record",
    "ضبط"
  ],
  [
    "Universal Controller",
    "کنترل عمومی"
  ],
  [
    "Brightness",
    "روشنایی"
  ],
  [
    "Theme",
    "پوسته"
  ],
  [
    "Accent",
    "رنگ تأکید"
  ],
  [
    "Auto Scan",
    "اسکن خودکار"
  ],
  [
    "Language",
    "زبان"
  ],
  [
    "English",
    "انگلیسی"
  ],
  [
    "Spanish",
    "اسپانیایی"
  ],
  [
    "NFC Reader",
    "کارت‌خوان NFC"
  ],
  [
    "NFC shared hardware",
    "سخت‌افزار مشترک NFC"
  ],
  [
    "Leaving NFC safely requires reading a tag. SELECT: Continue. LEFT: Cancel.",
    "خروج ایمن: برچسب؛ انتخاب یا لغو"
  ],
  [
    "Continue",
    "ادامه"
  ],
  [
    "Present a tag to the antenna. To leave, scan a tag or power off the device.",
    "برچسب را بخوانید یا دستگاه را خاموش کنید"
  ],
  [
    "Tag required",
    "برچسب لازم است"
  ],
  [
    "Present a tag to exit",
    "برای خروج برچسب را نزدیک کنید"
  ],
  [
    "NFC protected exit",
    "خروج محافظت‌شده NFC"
  ],
  [
    "Read tag",
    "خواندن برچسب"
  ],
  [
    "Exit blocked",
    "خروج مسدود است"
  ],
  [
    "Read tag or power off",
    "برچسب را بخوانید یا خاموش کنید"
  ],
  [
    "Reader unavailable — power off",
    "کارت‌خوان در دسترس نیست؛ خاموش کنید"
  ],
  [
    "Cancel cannot close this NFC session safely.",
    "لغو برای خروج ایمن NFC کافی نیست"
  ],
  [
    "Present an ISO14443A tag to exit.",
    "برای خروج برچسب ISO14443A را بخوانید"
  ],
  [
    "To exit, scan a tag. Otherwise power off the device.",
    "برای خروج اسکن کنید یا خاموش کنید"
  ],
  [
    "Present a tag to continue. Power off the device to leave.",
    "برای ادامه اسکن؛ برای خروج خاموش کنید"
  ],
  [
    "Reader unavailable",
    "کارت‌خوان در دسترس نیست"
  ],
  [
    "Present a tag to continue",
    "برای ادامه برچسب را نزدیک کنید"
  ],
  [
    "Waiting for the NFC reader...",
    "در انتظار کارت‌خوان NFC…"
  ],
  [
    "Waiting for an ISO14443A tag...",
    "در انتظار برچسب ISO14443A…"
  ],
  [
    "Present ISO14443A tag",
    "برچسب ISO14443A را نزدیک کنید"
  ],
  [
    "Tag detected",
    "برچسب پیدا شد"
  ],
  [
    "Scan",
    "اسکن"
  ],
  [
    "Dark",
    "تیره"
  ],
  [
    "Light",
    "روشن"
  ],
  [
    "[Dark]",
    "[تیره]"
  ],
  [
    "[Light]",
    "[روشن]"
  ],
  [
    "Orange",
    "نارنجی"
  ],
  [
    "Green",
    "سبز"
  ],
  [
    "MK Green",
    "سبز MK"
  ],
  [
    "Red",
    "قرمز"
  ],
  [
    "Cyan",
    "فیروزه‌ای"
  ],
  [
    "Purple",
    "بنفش"
  ],
  [
    "Yellow",
    "زرد"
  ],
  [
    "White",
    "سفید"
  ],
  [
    "Board",
    "برد"
  ],
  [
    "Build",
    "ساخت"
  ],
  [
    "Credits",
    "سازندگان"
  ],
  [
    "SELECT / tap to go back",
    "انتخاب یا لمس برای بازگشت"
  ],
  [
    "GNSS Satellites",
    "ماهواره‌های GNSS"
  ],
  [
    "Split",
    "تقسیم"
  ],
  [
    "Sky",
    "آسمان"
  ],
  [
    "Signals",
    "سیگنال‌ها"
  ],
  [
    "Strongest signals",
    "قوی‌ترین سیگنال‌ها"
  ],
  [
    "Waiting for position / GGA",
    "در انتظار موقعیت یا GGA"
  ],
  [
    "Center=overhead  Edge=horizon",
    "مرکز: بالا، لبه: افق"
  ],
  [
    "Display buffer failed",
    "خطای بافر نمایشگر"
  ],
  [
    "Freq:",
    "فرکانس:"
  ],
  [
    "Bit:",
    "بیت:"
  ],
  [
    "Data:",
    "داده:"
  ],
  [
    "Mode:",
    "حالت:"
  ],
  [
    "Status:",
    "وضعیت:"
  ],
  [
    "Sending...",
    "در حال ارسال…"
  ],
  [
    "Done!",
    "انجام شد!"
  ],
  [
    "TX blocked",
    "ارسال مسدود است"
  ],
  [
    "No valid capture yet",
    "هنوز ضبط معتبری نیست"
  ],
  [
    "Profile saved to EEPROM!",
    "پروفایل در EEPROM ذخیره شد"
  ],
  [
    "Save failed: storage full",
    "خطا: حافظه پر است"
  ],
  [
    "Delete a Saved Profile",
    "حذف پروفایل ذخیره"
  ],
  [
    "[!] Press [UP] to start",
    "برای شروع دکمه بالا را بزنید"
  ],
  [
    "[!] Preparing",
    "در حال آماده‌سازی"
  ],
  [
    "[*] Configuring channel to (",
    "تنظیم کانال:"
  ],
  [
    "[!] SSID list ready",
    "فهرست SSID آماده است"
  ],
  [
    "[!] Cycling all SSIDs",
    "Cycling all SSIDs"
  ],
  [
    "[*] Starting broadcast",
    "Starting broadcast"
  ],
  [
    "[!!] Random flood mode",
    "Random flood mode"
  ],
  [
    "[!!] Press [Select] to exit",
    "برای خروج انتخاب را بزنید"
  ],
  [
    "NRF Radios",
    "رادیوهای NRF"
  ],
  [
    "2: always use NRF1 + NRF2",
    "۲: همیشه NRF1 و NRF2"
  ],
  [
    "ALL: use every available NRF",
    "همه: NRFهای موجود"
  ],
  [
    "Saving...",
    "در حال ذخیره…"
  ],
  [
    "Saved to SD",
    "در SD ذخیره شد"
  ],
  [
    "Import",
    "وارد کردن"
  ],
  [
    "Rescan",
    "اسکن مجدد"
  ],
  [
    "Prev",
    "قبلی"
  ],
  [
    "Next",
    "بعدی"
  ],
  [
    "Reset",
    "بازنشانی"
  ],
  [
    "Flood",
    "Flood"
  ],
  [
    "Shuffle",
    "درهم‌ریزی"
  ],
  [
    "NFC DEVICE LOCK",
    "قفل دستگاه با NFC"
  ],
  [
    "Scan enrolled NFC card",
    "کارت NFC ثبت‌شده را اسکن کنید"
  ],
  [
    "NFC READER ERROR",
    "خطای کارت‌خوان NFC"
  ],
  [
    "Retrying - no bypass",
    "تلاش مجدد؛ بدون دور زدن"
  ],
  [
    "ACCESS DENIED",
    "دسترسی رد شد"
  ],
  [
    "Unknown NFC card",
    "کارت NFC ناشناس"
  ],
  [
    "DEVICE UNLOCKED",
    "دستگاه باز شد"
  ],
  [
    "Access granted",
    "دسترسی مجاز"
  ],
  [
    "Enable",
    "فعال کردن"
  ],
  [
    "Disable",
    "غیرفعال کردن"
  ],
  [
    "Lock is enabled",
    "قفل فعال است"
  ],
  [
    "Lock is disabled",
    "قفل غیرفعال است"
  ],
  [
    "Scan a card to enable",
    "برای فعال‌سازی کارت را اسکن کنید"
  ],
  [
    "NFC UNLOCK DISABLED",
    "بازکردن با NFC غیرفعال"
  ],
  [
    "NFC UNLOCK CONFIGURED",
    "بازکردن با NFC تنظیم شد"
  ],
  [
    "NVS ERROR",
    "خطای NVS"
  ],
  [
    "Stored UID erased",
    "شناسه ذخیره پاک شد"
  ],
  [
    "UID could not be erased",
    "شناسه پاک نشد"
  ],
  [
    "UID could not be stored",
    "شناسه ذخیره نشد"
  ],
  [
    "PN532 unavailable",
    "PN532 در دسترس نیست"
  ],
  [
    "Card stored - lock active on reboot",
    "کارت ذخیره شد؛ قفل پس از راه‌اندازی"
  ],
  [
    "PIN DEVICE LOCK",
    "قفل رمزی دستگاه"
  ],
  [
    "Enter PIN",
    "رمز را وارد کنید"
  ],
  [
    "Incorrect PIN",
    "رمز نادرست"
  ],
  [
    "PIN must contain 4-8 digits",
    "رمز باید ۴ تا ۸ رقم باشد"
  ],
  [
    "SET NEW PIN",
    "رمز جدید"
  ],
  [
    "CONFIRM PIN",
    "تأیید رمز"
  ],
  [
    "Enter PIN again",
    "رمز را دوباره وارد کنید"
  ],
  [
    "PIN MISMATCH",
    "عدم تطابق رمز"
  ],
  [
    "PINs do not match - try again",
    "رمزها یکسان نیستند؛ دوباره تلاش کنید"
  ],
  [
    "PIN UNLOCK DISABLED",
    "بازکردن با رمز غیرفعال"
  ],
  [
    "Stored PIN erased",
    "رمز ذخیره پاک شد"
  ],
  [
    "PIN could not be erased",
    "رمز پاک نشد"
  ],
  [
    "PIN UNLOCK CONFIGURED",
    "بازکردن با رمز تنظیم شد"
  ],
  [
    "PIN lock active on reboot",
    "قفل پس از راه‌اندازی فعال است"
  ],
  [
    "PIN could not be stored",
    "رمز ذخیره نشد"
  ],
  [
    "Russian",
    "روسی"
  ],
  [
    "Portuguese",
    "پرتغالی"
  ],
  [
    "Japanese",
    "ژاپنی"
  ],
  [
    "Thai",
    "تایلندی"
  ],
  [
    "Korean",
    "کره‌ای"
  ],
  [
    "Chinese",
    "فارسی"
  ],
  [
    "Ch:",
    "کانال:"
  ],
  [
    "IR Record",
    "ضبط مادون‌قرمز"
  ],
  [
    "Live IR Scope",
    "نمایش زنده IR"
  ],
  [
    "Signal Status",
    "وضعیت سیگنال"
  ],
  [
    "State: Captured",
    "وضعیت: ضبط شد"
  ],
  [
    "State: Sending",
    "وضعیت: ارسال"
  ],
  [
    "State: Listening",
    "وضعیت: دریافت"
  ],
  [
    "State: Capture too long",
    "وضعیت: ضبط بیش از حد طولانی"
  ],
  [
    "[!] IR capture overflow",
    "سرریز ضبط IR"
  ],
  [
    "Type:",
    "نوع:"
  ],
  [
    "Bits:",
    "بیت‌ها:"
  ],
  [
    "Raw:",
    "خام:"
  ],
  [
    "kHz:",
    "کیلوهرتز:"
  ],
  [
    "Name:",
    "نام:"
  ],
  [
    "Val:",
    "مقدار:"
  ],
  [
    "Activity",
    "فعالیت"
  ],
  [
    "Ready",
    "آماده"
  ],
  [
    "Pause",
    "مکث"
  ],
  [
    "Clear",
    "پاک کردن"
  ],
  [
    "Select",
    "انتخاب"
  ],
  [
    "Send",
    "ارسال"
  ],
  [
    "Capture",
    "ضبط"
  ],
  [
    "Reload",
    "بارگذاری مجدد"
  ],
  [
    "Browse",
    "مرور"
  ],
  [
    "Channel:",
    "کانال:"
  ],
  [
    "Scanning...",
    "در حال اسکن…"
  ],
  [
    "No devices found.",
    "دستگاهی یافت نشد"
  ],
  [
    "Frame buffer error",
    "خطای بافر تصویر"
  ],
  [
    "SD not available",
    "SD در دسترس نیست"
  ],
  [
    "SD not mounted",
    "SD متصل نیست"
  ],
  [
    "SD card not detected",
    "کارت SD پیدا نشد"
  ],
  [
    "SD busy. Try again.",
    "SD مشغول است؛ دوباره تلاش کنید"
  ],
  [
    "Open file failed",
    "باز کردن فایل ناموفق"
  ],
  [
    "Write failed",
    "خطای نوشتن"
  ],
  [
    "Read failed",
    "خطای خواندن"
  ],
  [
    "Delete",
    "حذف"
  ],
  [
    "Details",
    "جزئیات"
  ],
  [
    "Devices",
    "دستگاه‌ها"
  ],
  [
    "Networks",
    "شبکه‌ها"
  ],
  [
    "Auto",
    "خودکار"
  ],
  [
    "Listen",
    "دریافت"
  ],
  [
    "Log",
    "گزارش"
  ],
  [
    "Setup",
    "پیکربندی"
  ],
  [
    "View",
    "نمایش"
  ],
  [
    "Play",
    "پخش"
  ],
  [
    "Run",
    "اجرا"
  ],
  [
    "OK",
    "تأیید"
  ],
  [
    "Active",
    "فعال"
  ],
  [
    "Add",
    "افزودن"
  ],
  [
    "Already stored on SD",
    "قبلاً در SD ذخیره شده"
  ],
  [
    "BLE: low memory",
    "حافظه BLE کم است"
  ],
  [
    "Cannot create /ir",
    "ساخت مسیر /ir ناموفق"
  ],
  [
    "Capture a signal first",
    "ابتدا سیگنال را ضبط کنید"
  ],
  [
    "Capture/import it again",
    "دوباره ضبط یا وارد کنید"
  ],
  [
    "Connecting Wi-Fi",
    "اتصال به وای‌فای"
  ],
  [
    "Delete FAILED",
    "حذف ناموفق"
  ],
  [
    "Delete selected item?",
    "مورد انتخابی حذف شود؟"
  ],
  [
    "Delete this script?",
    "این اسکریپت حذف شود؟"
  ],
  [
    "Description:",
    "توضیح:"
  ],
  [
    "Empty folder",
    "پوشه خالی"
  ],
  [
    "Exit and try again",
    "خارج شوید و دوباره تلاش کنید"
  ],
  [
    "Finding hidden SSIDs.",
    "جستجوی شبکه‌های مخفی"
  ],
  [
    "Force",
    "اجباری"
  ],
  [
    "Initializing SD...",
    "آماده‌سازی SD…"
  ],
  [
    "Initializing [do not exit]",
    "آماده‌سازی؛ خارج نشوید"
  ],
  [
    "Initializing...",
    "آماده‌سازی…"
  ],
  [
    "Insert SD card with",
    "کارت SD را وارد کنید با"
  ],
  [
    "Invalid calibration",
    "کالیبراسیون نامعتبر"
  ],
  [
    "Invalid capture",
    "ضبط نامعتبر"
  ],
  [
    "Keeping factory profile",
    "حفظ پروفایل کارخانه"
  ],
  [
    "Key not available in this profile",
    "کلید در این پروفایل موجود نیست"
  ],
  [
    "Looking for WPS APs.",
    "جستجوی نقاط WPS"
  ],
  [
    "No Manufacturer Data",
    "داده سازنده موجود نیست"
  ],
  [
    "No Service Data",
    "داده سرویس موجود نیست"
  ],
  [
    "No Service UUID",
    "شناسه سرویس موجود نیست"
  ],
  [
    "No WPS networks found.",
    "شبکه WPS یافت نشد"
  ],
  [
    "No capture to save yet.",
    "هنوز ضبطی برای ذخیره نیست"
  ],
  [
    "No compatible tracker found",
    "ردیاب سازگار یافت نشد"
  ],
  [
    "No credentials",
    "No credentials"
  ],
  [
    "No fix yet",
    "هنوز موقعیت مشخص نیست"
  ],
  [
    "No hidden SSIDs found.",
    "شبکه مخفی یافت نشد"
  ],
  [
    "No hosts found.",
    "میزبانی یافت نشد"
  ],
  [
    "No networks found.",
    "شبکه‌ای یافت نشد"
  ],
  [
    "No saved profiles.",
    "پروفایل ذخیره‌ای نیست"
  ],
  [
    "No script selected",
    "اسکریپتی انتخاب نشده"
  ],
  [
    "No selection",
    "بدون انتخاب"
  ],
  [
    "Not paired/connected",
    "جفت یا متصل نیست"
  ],
  [
    "Nothing captured",
    "چیزی ضبط نشده"
  ],
  [
    "Open",
    "باز کردن"
  ],
  [
    "Press Delete again to confirm",
    "برای تأیید دوباره حذف را بزنید"
  ],
  [
    "Press Rescan.",
    "اسکن مجدد را بزنید"
  ],
  [
    "Protocol not enabled in build",
    "پروتکل در این نسخه فعال نیست"
  ],
  [
    "Rebooting...",
    "راه‌اندازی مجدد…"
  ],
  [
    "Returning...",
    "بازگشت…"
  ],
  [
    "SD card OK",
    "کارت SD سالم است"
  ],
  [
    "SD mount failed",
    "اتصال SD ناموفق"
  ],
  [
    "SD remove failed",
    "جدا کردن SD ناموفق"
  ],
  [
    "Scan Status",
    "وضعیت اسکن"
  ],
  [
    "Scripts Found:",
    "اسکریپت‌های یافت‌شده:"
  ],
  [
    "Starting SD Update...",
    "شروع به‌روزرسانی SD…"
  ],
  [
    "Starting Web OTA...",
    "شروع به‌روزرسانی وب…"
  ],
  [
    "Startup failed",
    "راه‌اندازی ناموفق"
  ],
  [
    "Touch Start to update",
    "برای به‌روزرسانی شروع را لمس کنید"
  ],
  [
    "Touch and hold for more options",
    "برای گزینه‌ها لمس را نگه دارید"
  ],
  [
    "Touch and release target",
    "هدف را لمس و رها کنید"
  ],
  [
    "Touch to retry",
    "برای تلاش مجدد لمس کنید"
  ],
  [
    "Touch to retry or Back",
    "برای تلاش مجدد لمس کنید یا بازگردید"
  ],
  [
    "Too many files in /ir",
    "فایل‌های /ir بیش از حد زیادند"
  ],
  [
    "Update OK!",
    "به‌روزرسانی موفق!"
  ],
  [
    "Updating...",
    "در حال به‌روزرسانی…"
  ],
  [
    "Use 'Refresh' to scan for scripts",
    "برای یافتن اسکریپت‌ها تازه‌سازی کنید"
  ],
  [
    "Use icons above for quick actions",
    "از نمادهای بالا استفاده کنید"
  ],
  [
    "Wait a moment.",
    "کمی صبر کنید"
  ],
  [
    "Wait for SAVE / R-SAVE",
    "منتظر ذخیره باشید"
  ],
  [
    "Web OTA Started...",
    "به‌روزرسانی وب شروع شد…"
  ],
  [
    "Web server ready!",
    "وب‌سرور آماده است!"
  ],
  [
    "Wi-Fi OK",
    "وای‌فای سالم"
  ],
  [
    "2.4 GHz Spectrum",
    "طیف ۲٫۴ گیگاهرتز"
  ],
  [
    "2.4GHz Scanner",
    "اسکنر ۲٫۴ گیگاهرتز"
  ],
  [
    "802.11 monitor - standby",
    "پایش 802.11 آماده‌به‌کار"
  ],
  [
    "A match is a warning only,",
    "تطابق فقط یک هشدار است"
  ],
  [
    "Access via browser",
    "دسترسی از مرورگر"
  ],
  [
    "Add SD profiles:",
    "افزودن پروفایل SD:"
  ],
  [
    "Back  Check = save to SD",
    "بازگشت؛ تأیید = ذخیره در SD"
  ],
  [
    "Clone Access Point",
    "Clone Access Point"
  ],
  [
    "Credentials List:",
    "Credentials List:"
  ],
  [
    "Direction: retry  Center: exit",
    "جهت: تلاش مجدد؛ وسط: خروج"
  ],
  [
    "Double-tap to execute",
    "برای اجرا دو بار لمس کنید"
  ],
  [
    "Executing…",
    "در حال اجرا…"
  ],
  [
    "Export",
    "خروجی گرفتن"
  ],
  [
    "Go start/stop",
    "شروع یا توقف"
  ],
  [
    "Info",
    "اطلاعات"
  ],
  [
    "Inject",
    "Inject"
  ],
  [
    "IR hardware unavailable",
    "سخت‌افزار IR در دسترس نیست"
  ],
  [
    "PN532 not found. Check SPI wiring/pins.",
    "PN532 یافت نشد؛ SPI را بررسی کنید"
  ],
  [
    "VS1838B receiver was not detected on GPIO21.",
    "گیرنده VS1838B روی GPIO21 یافت نشد"
  ],
  [
    "Please Wait",
    "لطفاً صبر کنید"
  ],
  [
    "Profile",
    "پروفایل"
  ],
  [
    "Replay",
    "بازپخش"
  ],
  [
    "Packets",
    "بسته‌ها"
  ],
  [
    "RF Status",
    "وضعیت RF"
  ],
  [
    "Raw read failed",
    "خواندن داده خام ناموفق"
  ],
  [
    "SD Status:",
    "وضعیت SD:"
  ],
  [
    "SD Update",
    "به‌روزرسانی SD"
  ],
  [
    "Scanning WiFi",
    "اسکن وای‌فای"
  ],
  [
    "Networks:",
    "شبکه‌ها:"
  ],
  [
    "Page",
    "صفحه"
  ],
  [
    "Starting deauth monitor",
    "شروع پایش قطع اتصال"
  ],
  [
    "Scanning WiFi networks",
    "اسکن شبکه‌های وای‌فای"
  ],
  [
    "Current SSID:",
    "SSID فعلی:"
  ],
  [
    "Status: Active",
    "وضعیت: فعال"
  ],
  [
    "Status: Inactive",
    "وضعیت: غیرفعال"
  ],
  [
    "Access Point started",
    "نقطه دسترسی شروع شد"
  ],
  [
    "Access Point start failed",
    "شروع نقطه دسترسی ناموفق"
  ],
  [
    "Access Point stopped",
    "نقطه دسترسی متوقف شد"
  ],
  [
    "DNS server started",
    "سرور DNS شروع شد"
  ],
  [
    "DNS server stopped",
    "سرور DNS متوقف شد"
  ],
  [
    "Web server started",
    "وب‌سرور شروع شد"
  ],
  [
    "Web server stopped",
    "وب‌سرور متوقف شد"
  ],
  [
    "Attack already active",
    "Attack already active"
  ],
  [
    "Attack already inactive",
    "Attack already inactive"
  ],
  [
    "Looking for nearby APs",
    "جستجوی شبکه‌های نزدیک"
  ],
  [
    "Press Scan to retry or Back to cancel",
    "برای تکرار اسکن؛ برای لغو بازگشت"
  ],
  [
    "Pick",
    "انتخاب"
  ],
  [
    "Clone",
    "Clone"
  ],
  [
    "Creds",
    "Creds"
  ],
  [
    "Scanning.",
    "در حال اسکن"
  ],
  [
    "Select Category",
    "انتخاب دسته"
  ],
  [
    "Tag Details",
    "جزئیات برچسب"
  ],
  [
    "Tap row or Pick to clone",
    "Tap row or Pick to clone"
  ],
  [
    "Target: All hidden APs",
    "Target: All hidden APs"
  ],
  [
    "WiGLE config",
    "تنظیم WiGLE"
  ],
  [
    "not proof of a skimmer.",
    "اثبات وجود اسکیمر نیست"
  ],
  [
    "Sound",
    "صدا"
  ],
  [
    "@nav.scan",
    "اسکن"
  ],
  [
    "@nav.rescan",
    "تکرار"
  ],
  [
    "@nav.prev",
    "قبلی"
  ],
  [
    "@nav.next",
    "بعدی"
  ],
  [
    "@nav.view",
    "نمایش"
  ],
  [
    "@nav.back",
    "برگشت"
  ],
  [
    "@nav.exit",
    "خروج"
  ],
  [
    "@nav.open",
    "باز"
  ],
  [
    "@nav.refresh",
    "تازه"
  ],
  [
    "User",
    "کاربر"
  ],
  [
    "Pass",
    "رمز"
  ],
  [
    "SSID",
    "SSID"
  ],
  [
    "Persian",
    "فارسی"
  ]
]

def generate(font, output_dir):
    if not features.check_feature("raqm"):
        raise RuntimeError("Pillow with libraqm is required")
    with TTFont(font) as tt:
        cmap = tt.getBestCmap()
    strings = {v for _, v in TRANSLATIONS if not v.isascii()}
    missing = {c for s in strings for c in s if not c.isspace() and
               unicodedata.category(c) != "Cf" and ord(c) not in cmap}
    if missing:
        raise ValueError(f"Missing font glyphs: {sorted(missing)}")
    if len({fnv1a(s) for s in strings}) != len(strings):
        raise ValueError("Persian UI hash collision")
    if len({k for k, _ in TRANSLATIONS}) != len(TRANSLATIONS):
        raise ValueError("Duplicate translation keys")
    output_dir.mkdir(parents=True, exist_ok=True)
    esc = lambda s: json.dumps(s, ensure_ascii=False)
    mapping = ["// Generated Persian UI labels; technical names and unknown keys stay English.",
               "#pragma once",
               "struct PersianUiTranslation { const char* en; const char* fa; };",
               "static const PersianUiTranslation kPersianUiTranslations[] = {"]
    mapping += [f"  {{{esc(k)}, {esc(v)}}}," for k, v in TRANSLATIONS]
    mapping += ["};", ""]
    (output_dir / "PersianUiTranslations.h").write_text("\n".join(mapping), encoding="utf-8")
    data = bytearray()
    entries = []
    for value in sorted(strings):
        compact = any(k.startswith("@nav.") and v == value for k, v in TRANSLATIONS)
        bitmap, _ = shaped_bitmap(value, font, 48 if compact else 288, 18 if compact else 22, 18 if compact else 20)
        stride = (bitmap.width + 7) // 8
        packed = pack(bitmap)
        assert len(packed) == stride * bitmap.height
        assert all(bool(bitmap.getpixel((x, y))) == bool(packed[y * stride + x // 8] & (0x80 >> (x % 8)))
                   for y in range(bitmap.height) for x in range(bitmap.width))
        entries.append((fnv1a(value), value, bitmap.width, bitmap.height, stride, len(data)))
        data.extend(packed)
    hdr = ["// Generated Persian UI assets; DejaVu Sans; see the font license.",
           "#pragma once", "#include <Arduino.h>",
           "struct PersianUiAsset { uint32_t hash; const char* text; uint16_t width, height, stride; uint32_t offset; };",
           "static const PersianUiAsset kPersianUiAssets[] PROGMEM = {"]
    for h, s, w, ht, stride, offset in sorted(entries):
        hdr.append(f"  {{0x{h:08x}u, {esc(s)}, {w}, {ht}, {stride}, {offset}u}},")
    hdr += ["};", "static const uint8_t kPersianUiBitmap[] PROGMEM = {"]
    for i in range(0, len(data), 24):
        hdr.append("  " + ",".join(f"0x{b:02x}" for b in data[i:i+24]) + ",")
    hdr += ["};", "static constexpr size_t kPersianUiAssetCount = sizeof(kPersianUiAssets) / sizeof(kPersianUiAssets[0]);", ""]
    (output_dir / "PersianUiAssets.h").write_text("\n".join(hdr), encoding="utf-8")
    print(f"{len(TRANSLATIONS)} UI labels; {len(entries)} shaped Persian bitmaps; {len(data)} bitmap bytes verified")

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--font", type=Path, default=Path("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"))
    p.add_argument("--output-dir", type=Path, default=Path("ESP32-DIV"))
    a = p.parse_args()
    generate(a.font, a.output_dir)
