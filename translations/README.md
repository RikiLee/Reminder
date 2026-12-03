# Translations

The source language of the application is Chinese (`zh_CN`). English is provided by
`reminder_en.ts`.

- The build runs `lrelease` and embeds the generated `reminder_en.qm` at
  `:/i18n/reminder_en.qm`.
- To add or update source strings, run the CMake target `update_translations`
  (or `Reminder_lupdate`), translate the new entries in `reminder_en.ts`, then rebuild.
- The selected language is stored with `QSettings` under `ui/language` and is
  restored on the next start. On first start it follows the system language.
