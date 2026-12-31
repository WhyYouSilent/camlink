<div align="center">
  <img src="mark.svg" alt="CamLink" width="104">
  <h1>CamLink</h1>
  <p><strong>Телефон вместо веб-камеры. Экран Android на ПК.</strong></p>
  <p>Windows · iPhone · Android · Discord · OBS</p>
  <p><a href="https://github.com/WhyYouSilent/camlink/releases/latest/download/CamLink-Setup.exe"><strong>Скачать CamLink</strong></a> &nbsp;·&nbsp; <a href="https://github.com/WhyYouSilent/camlink/releases/latest">Последняя версия</a> &nbsp;·&nbsp; <a href="https://t.me/silentnotfound">Telegram</a></p>
</div>

---

Сделал CamLink для тех, кому нужна вебка на ПК, а под рукой уже есть телефон. Подключаешься по QR-коду через браузер и используешь камеру в Discord или OBS. Экран Android тоже можно вывести прямо в приложение.

## Что есть сейчас

| Режим | Подключение | Возможности |
| :--- | :--- | :--- |
| Камера iPhone и Android | HTTPS / WebRTC | Просмотр, видеозвонки, OBS и запись |
| Экран Android | USB | Просмотр и управление с разрешения |
| Экран iPhone | Пока недоступен | Возможно, появится в следующих обновлениях |

Есть выбор качества, поворот, зеркало, кадрирование и статистика FPS. Для виртуальной CamLink Camera нужна Windows 11 x64. Форматы: 720p30, 1080p30 и 1080p60; реальный FPS зависит от телефона, сети и ПК.

## Как подключить

**Камера:** запусти CamLink, подключи ПК и телефон к одной доверенной сети, отсканируй QR-код и разреши камеру в браузере.

**Android:** подключи телефон по USB, разреши USB-отладку и выбери устройство в CamLink.

Если WebRTC не соединяется, попробуй HTTPS. VPN и другие сетевые ограничения могут мешать подключению.

## Обновления

Сейчас актуальна [CamLink 1.0](https://github.com/WhyYouSilent/camlink/releases/tag/v1.0.0). Для первого перехода со старой версии нужен полный Setup: проверь обновления в трее или скачай свежий [Setup](https://github.com/WhyYouSilent/camlink/releases/latest/download/CamLink-Setup.exe). Если установка не запускается автоматически, полностью выйди из CamLink через трей и запусти Setup вручную. Старую рабочую виртуальную камеру вручную удалять не нужно.

В 1.0 добавил загрузку небольших проверяемых патчей вместо всего установщика. На тесте между двумя старыми подписанными сборками патч занял 4,75 МБ вместо 120,64 МБ и восстановил новый Setup байт в байт. Реальный переход с 1.0 на 1.1 ещё проверим. Если подходящей копии в кеше нет или патч не проходит проверку, скачивается полный Setup.

Проверка обновлений включена по умолчанию, если ты не отключил её в настройках. Установку нужно подтвердить в приложении.

[История версий](https://github.com/WhyYouSilent/camlink/releases) · [Исходники и лицензии AirPlay 1.0](airplay-source/1.0.0/README.md) · [Лицензия Zstandard](licenses/zstd/LICENSE.txt) · [0.15.12](airplay-source/0.15.12/README.md) · [0.15.11](airplay-source/0.15.11/README.md)

## Баги и идеи

Если что-то не получается, отпиши в [Issues](https://github.com/WhyYouSilent/camlink/issues) или в [Telegram](https://t.me/silentnotfound). Укажи модель телефона, версию Windows и в каком режиме возник баг. Не отправляй личные кадры, QR-коды или приватные ссылки подключения.

Не отключай брандмауэр ради подключения. Скачивай сборки из официальных релизов. CamLink проверяет свои подписанные файлы обновлений; это не подпись Windows Authenticode.

---

<p align="center">by <a href="https://github.com/WhyYouSilent">WhyYouSilent</a> · <a href="https://t.me/silentnotfound">silent.exe</a></p>
