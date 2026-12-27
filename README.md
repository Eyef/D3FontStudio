# D3 Font Studio

**Languages:** [English](#english) · [Русский](#русский) · [Polski](#polski) · [Čeština](#čeština) · [Magyar](#magyar) · [Français](#français) · [Deutsch](#deutsch) · [Italiano](#italiano) · [Español](#español)

---

## English

D3 Font Studio converts TrueType/OpenType fonts (`.ttf`, `.otf`, `.ttc`) into the bitmap font format of Doom 3 (2004) and The Dark Mod: a `.dat` descriptor plus `.tga`/`.dds` texture pages. It is a redesigned version of the console tool **ExportUnicodeFontToDoom3 v1.2** by Geep (The Dark Mod), which goes back to **ExportFontToDoom3** by Grant Davies (2005).

The package contains two programs built from the same core:

- **D3FontStudio.exe** — graphical version (Windows, version 1.2);
- **ExportUnicodeFontToDoom3.exe** — console version (banner v2.0), command-line compatible with v1.2 and extended with new options.

### What is different from the original v1.2

- **No external DLLs.** The original needed `DevIL.dll`, `ILU.dll` and `ILUT.dll` (DevIL 1.6.7) next to the executable. DevIL is no longer used: TGA, DDS and DAT files are written by the program itself. FreeType is linked statically and the executables are built statically, so each program is a single `.exe` that needs no additional DLLs or runtime.
- **FreeType 2.15.0 instead of 2.2.1.** Glyphs are rasterized by the current FreeType, so glyph pixels and metrics differ from the old tool (for the better). TrueType fonts are hinted by FreeType's own auto-hinter: the old version could lose the dots on "i" and "j" at 12 pt in fonts such as Microgramma. The new "Smoothing" option selects "sharp" pixel-snapped letters (default, recommended) or softer "light" hinting, which follows the font outlines more closely.
- **Graphical interface.** Three tabs: Font and options, Character table, Preview. The interface is available in 9 languages (Russian, English, Polish, Czech, Hungarian, French, German, Italian, Spanish); English is selected by default. Console messages remain in English.
- **Built-in code pages.** An external `unicodeMap` file is no longer required: 17 encodings are built in (Windows-1250/1251/1252/1253/1254/1257, ISO-8859-1/2/5/9/15/16, KOI8-R, KOI8-U, CP866 and two presets for The Dark Mod: `tdm-latin` and `tdm-russian`). A `unicodeMap` file in unicode.org "Format A" can still be loaded, and the table can be edited in the program.
- **Character table editor.** All 256 slots are shown as a grid: white — the character is in the font, red — missing in the font, yellow — changed by hand, grey — unused. For the selected slot you can enter a character or its hexadecimal Unicode code, remove it or restore it from the code page. The table can be loaded and saved as a `.map` file (Format A); if it was changed by hand, it is saved next to the font automatically when the font is created.
- **Preview.** The Preview tab draws sample text at the chosen size the way the engine lays it out, or shows the generated texture pages. You can zoom (1×–4×), show glyph boxes, switch the background, and hover over a glyph on a texture to see its metrics and texture coordinates. The sample text is editable. The preview follows the engine layout but not all of its effects (such as glow).
- **DDS options.** DDS files can be DXT3 (default, the format of the stock game fonts), DXT5 (slightly smoother letter edges) or uncompressed RGBA (lossless, four times larger). Full mipmap chains are written.
- **Mod layout.** The result can be written either to a separate folder named after the font, or directly into the mod structure: `fonts/<language>/<name>/` for DAT and TGA, `dds/fonts/<language>/<name>/` for DDS.
- **Settings, drag and drop, command line.** Settings can be saved to and loaded from a `.d3font` file; the last session is restored on the next start (`%APPDATA%\D3FontStudio\last.d3font`). Files can be dropped onto the window: fonts (`.ttf`/`.otf`/`.ttc`), a `.dat` for `placeAt`, `.map`/`.txt` character maps and `.d3font` settings. The window shows the equivalent console command for the current settings, with a Copy button.
- **Fixes.** For glyphs reaching left of the origin, the original also added their left offset to `xSkip`, which left an extra gap after them at small sizes; this is fixed. The font name is still cut to fit the DAT, but the warning and the limits are now correct (17 characters for a given name, 16 for a name taken from the font file).
- **Compatibility kept.** The DAT format (20548 bytes, 256 character slots), texture naming (`<name>_<page>_<size>.tga/.dds`, `fontImage_<size>.dat`), packing logic and all v1.2 command-line options work as before. The output was tested in Doom 3.
- **Source code.** The code is much smaller than the original: 11 files in `src\` instead of about 40, with no DevIL libraries or wrappers. One shared core is used by both the console and the GUI version.

### Package contents

```
D3FontStudio.exe               graphical version
ExportUnicodeFontToDoom3.exe   console version (compatible with v1.2)
LICENSE                        GNU GPL v3 license text
source\
  build.sh                     build script (MSYS2 / MinGW-w64)
  src\core\                    shared core: FreeType rendering, TGA/DDS/DAT writers, code pages, translations
  src\cli\                     console front end
  src\gui\                     Windows interface
  third_party\freetype-2.15.0\ FreeType 2.15.0 source (with its LICENSE.TXT)
```

### Requirements

Windows 7 or newer, 32- or 64-bit. Both executables are 32-bit, statically linked and need no additional DLLs or runtime. The GUI is DPI-aware.

### Using D3 Font Studio

The interface starts in English; the language is chosen in the Language menu and remembered. On the first start the code page follows the Windows display language (Windows-1251 for Russian, Windows-1250 for Polish, Czech and Hungarian, Windows-1252 otherwise), the output folder is `Documents\D3Fonts`, sizes 12, 24 and 48 are selected, and TGA output is on.

**Tab "Font and options"**

- **File** — the source font: type a path, press Browse or drop a file onto the window. Below it the font family is shown, along with how many characters of the chosen code page are missing in the font.
- **Name in game** — the font name in game and the prefix of texture names: Latin letters, digits and `_`, up to 17 characters (16 if the font needs 10 or more textures). For the stock Doom 3 fonts the names are, for example, `bank` (BankGothic), `micro` (Microgramma) and `an` (Arial). The counter next to the field shows the length; characters that do not fit are replaced by `_`.
- **Code page** — which 256 Unicode characters fill the font's 256 slots. Russian Doom 3 uses Windows-1251; for The Dark Mod there are the `tdm-russian` and `tdm-latin` presets with TDM-specific positions.
- **Output / Folder** — where the result is written. "A folder named after the font": `<folder>\<name>\`. "Into a mod": `<folder>\fonts\<language>\<name>\` and `dds\fonts\<language>\<name>\` for DDS, where `<folder>` is the mod root (for The Dark Mod, the mission folder) and the language is the folder the game reads for that language (`english`, `russian`, `polish`, `czech`, `hungarian`, `french`, `german`, `italian`, `spanish`; you can also type another one).
- **Textures** — TGA and/or DDS, and the DDS format: DXT3 (as in the game), DXT5 or RGBA.
- **Sizes** — 12, 24 and 48 are on by default; other sizes (4–200) can be added, separated by spaces or commas.
- **glyphScale** — "48 / size (what the game expects)" (default in the GUI) or "largest / size (original tool)". They are the same when 48 pt is selected.
- **Appearance and packing** — Bolding (−128…256 in 1/64 pixel; >0 thicker, <0 thinner); Away from edge (0–15 empty pixels at the top and left of each texture, e.g. for the glow of the Mason font); Compact packing (tighter packing, about half as many textures at 48 pt); High resolution, hirez (512×512 textures with glyphs drawn at double size; on-screen metrics stay the same); xOffsetFix (font — shift the whole font, default; glyph — only the affected glyphs; none — no fix); Offsets like the old tool (compatibility); No x offset warnings; Smoothing (sharp / soft).
- **Advanced** — First texture number (`-startFileNumber`, for supplementing an existing font); `placeAt (DAT)` — experimental: take glyph positions from an existing DAT file (one size only, usually with hirez). The button "Take name and size from DAT" copies the font name and point size from the chosen DAT file.

Tooltips on the controls give the console equivalent of each option.

**Tab "Character table"**

Choose a code page or load a `.map` file. The grid shows all 256 byte codes. Click a cell to edit it on the right: enter a character or its hexadecimal Unicode code and press Apply, or remove the character (Del) / restore it from the code page. "Save map…" writes a `.map` file in Format A. If the table was edited by hand, it is saved as `<output folder>\<name>.map` when the font is created; the command line shown in the window refers to that file.

**Tab "Preview"**

Press "Preview" (or the Preview button at the bottom) to build a preview with the current settings. Choose a size; "Text" shows the sample text rendered as in the game (the sample text can be edited in the field above the canvas), "Textures" shows the generated pages. You can choose zoom 1×–4×, show glyph boxes, switch the background (dark, light, checker) and hover the mouse over a glyph on a texture to see its byte code, Unicode, size, `top`, `xSkip` and texture name. Red frames in the text mark characters that are not in the selected code page.

**Creating the font and adding it to the game**

Press "Create font" (bottom right). If the target folder already contains the font, the program asks before overwriting. After export it offers to open the output folder. A custom character map is saved as `<name>.map` next to the font.

- Mod structure: `<mod root>\fonts\<language>\<name>\fontImage_<size>.dat` with the TGA files, and DDS files in `<mod root>\dds\fonts\<language>\<name>\`. In Doom 3 the base folder is `base\`; in The Dark Mod it is the mission folder (or a `.pk4` inside it).
- A `.pk4` is an ordinary zip archive: pack the `fonts` and `dds` folders into it.
- To replace a stock font, use its folder name as the name in game (in Doom 3: `an`, `bank`, `micro`) and the language folder the game reads.
- Check the result in the game: the preview follows the engine layout, but not all of its effects.

### Console version

```
ExportUnicodeFontToDoom3.exe <font file> (-unicodeMap <file> | -codepage <id>) [options]
```

`-help`, `-?` or `-h` print the usage. Switches may start with `-` or `/`. Examples:

```
ExportUnicodeFontToDoom3.exe C:\fonts\Arial.ttf -codepage cp1251 -name an -textureFormat tga -textureFormat dds -out C:\game\base -modLayout russian
ExportUnicodeFontToDoom3.exe -listCodepages
```

| Option | Description |
|---|---|
| `-size <pt>` | Point size (4–200), repeatable; default 12, 24, 48. |
| `-name <name>` | Font name in game and texture prefix (up to 17 characters). |
| `-xOffsetFix <none\|glyph\|font>` | How to handle glyphs reaching left of the origin; default `font`. |
| `-textureFormat <tga\|dds>` | Texture format, repeatable; default `tga`. |
| `-noXOffsetWarnings` | Suppress x offset warnings. |
| `-unicodeMap <file>` | Character map in unicode.org "Format A". |
| `-startFileNumber <0..99>` | Number of the first texture. |
| `-awayFromEdge <0..15>` | Empty pixels at the top and left of each texture. |
| `-compact` | Compact glyph packing. |
| `-hirez`, `-hires` | 512×512 textures with glyphs at double size. |
| `-bolding <-128..256>` | Embolden (>0) or thin (<0) outlines, in 1/64 pixel. |
| `-placeAt <DAT>`, `-inPlace <DAT>` | Experimental: take glyph positions from an existing DAT file. |
| `-codepage <id>` | **New.** Use a built-in code page instead of `-unicodeMap`. |
| `-listCodepages` | **New.** List the built-in code pages and exit. |
| `-out <folder>` | **New.** Base output folder; default is the current folder. |
| `-modLayout <language>` | **New.** Write into `fonts/<language>/<name>/` and `dds/fonts/<language>/<name>/`. |
| `-ddsFormat <dxt3\|dxt5\|rgba>` | **New.** DDS format; default `dxt3`. |
| `-engineScale` | **New.** `glyphScale = 48 / size`; the default is largest size / size. |
| `-legacyXOffset` | **New.** Measure left offsets on code points 0–255 like the old tool. |
| `-lightHinting` | **New.** Softer letter shapes. |

By default the console version writes to the current folder, outputs TGA and keeps the original `glyphScale` rule, as v1.2 did.

### Building from source

Requirements: MSYS2 with the MinGW-w64 toolchain (the script uses the 32-bit `i686-w64-mingw32-` prefix by default; set `CROSS=` for native MSYS2 `mingw32` or another prefix). The FreeType 2.15.0 source is already included. In the `source` folder run:

```
sh build.sh
```

The script compiles a static FreeType library and both programs into `source\bin`. No DevIL or other third-party libraries are needed. The source is plain C++17 with the Win32 API, so it can also be compiled with another compiler (the script is the reference build); Visual Studio project files are not included.

### Credits and license

- ExportFontToDoom3 © Grant Davies, 2005.
- ExportUnicodeFontToDoom3 v1.2 — Geep, The Dark Mod, 2025–2026; based on ExportFontToDoom3All256 and work by Crispy and other TDM contributors. Distributed under the open-source license of The Dark Mod (GPLv3 or later).
- FreeType 2.15.0 © The FreeType Project (www.freetype.org); see `source\third_party\freetype-2.15.0\LICENSE.TXT`. Portions of this software are copyright © 2026 The FreeType Project (www.freetype.org). All rights reserved.
- D3 Font Studio is distributed under the GNU General Public License, version 3 or any later version (GPL-3.0-or-later); see `LICENSE`.

---

## Русский

D3 Font Studio преобразует шрифты TrueType/OpenType (`.ttf`, `.otf`, `.ttc`) в растровый формат шрифтов игры Doom 3 (2004) и The Dark Mod: файл описания `.dat` и страницы текстур `.tga`/`.dds`. Это переработанная версия консольной программы **ExportUnicodeFontToDoom3 v1.2** (автор — Geep, The Dark Mod), которая, в свою очередь, основана на **ExportFontToDoom3** Гранта Дэвиса (2005).

В комплект входят две программы, собранные из одного и того же ядра:

- **D3FontStudio.exe** — версия с графическим интерфейсом (Windows, версия 1.2);
- **ExportUnicodeFontToDoom3.exe** — консольная версия (в заголовке v2.0), совместимая по параметрам командной строки с v1.2 и расширенная новыми возможностями.

### Что изменилось по сравнению с оригинальной v1.2

- **Никаких внешних DLL.** Оригиналу рядом с exe требовались `DevIL.dll`, `ILU.dll` и `ILUT.dll` (DevIL 1.6.7). Теперь DevIL не используется: файлы TGA, DDS и DAT программа записывает сама. FreeType подключается статически, сами программы тоже собраны статически, поэтому каждая из них — один файл `.exe`, которому не нужны ни дополнительные DLL, ни распространяемый пакет среды выполнения.
- **FreeType 2.15.0 вместо 2.2.1.** Символы растеризуются актуальной версией FreeType, поэтому пиксели и метрики глифов отличаются от старой программы (в лучшую сторону). Для шрифтов TrueType используется собственный автохинтер FreeType: старая версия могла терять точки над «i» и «j» при размере 12 pt в таких шрифтах, как Microgramma. Новая настройка «Сглаживание» позволяет выбрать «чёткое» сглаживание с привязкой к пикселям (по умолчанию, рекомендуется) или «мягкое» (light hinting), которое точнее следует очертаниям шрифта.
- **Графический интерфейс.** Три вкладки: шрифт и параметры, таблица символов и предпросмотр. Интерфейс переведён на 9 языков (русский, английский, польский, чешский, венгерский, французский, немецкий, итальянский, испанский); по умолчанию выбран английский. Сообщения консольной версии остаются на английском.
- **Встроенные кодировки.** Внешний файл `unicodeMap` больше не обязателен: в программу встроены 17 кодировок (Windows-1250/1251/1252/1253/1254/1257, ISO-8859-1/2/5/9/15/16, KOI8-R, KOI8-U, CP866 и два набора для The Dark Mod: `tdm-latin` и `tdm-russian`). Файл `unicodeMap` в формате «Format A» с unicode.org по-прежнему можно загрузить, а таблицу символов — отредактировать прямо в программе.
- **Редактор таблицы символов.** Все 256 ячеек показаны сеткой: белые — символ есть в шрифте, красные — символа в шрифте нет, жёлтые — изменены вручную, серые — не используются. Для выбранной ячейки можно ввести символ или его шестнадцатеричный код Unicode, удалить символ или вернуть его из кодировки. Таблицу можно загрузить и сохранить в файл `.map` (Format A). Если таблица изменялась вручную, при создании шрифта она автоматически сохраняется рядом со шрифтом.
- **Предпросмотр.** Вкладка «Предпросмотр» показывает текст выбранным шрифтом и размером так, как его раскладывает движок, либо сгенерированные страницы текстур. Можно менять масштаб (1×–4×), включить рамки глифов, выбрать фон, навести мышь на глиф на текстуре и увидеть его метрики и координаты на текстуре. Текст образца можно изменить. Предпросмотр повторяет раскладку движка, но не все его эффекты (например, свечение).
- **Форматы DDS.** DDS можно сохранять в DXT3 (по умолчанию — формат оригинальных шрифтов игры), DXT5 (края букв чуть плавнее) или в несжатый RGBA (без потерь, но вчетверо больше). Записывается полная цепочка мип-уровней.
- **Раскладка для мода.** Результат можно сохранить как в отдельную папку с именем шрифта, так и сразу в структуру мода: `fonts/<язык>/<имя>/` для DAT и TGA и `dds/fonts/<язык>/<имя>/` для DDS.
- **Настройки, перетаскивание, командная строка.** Настройки можно сохранять и загружать через файл `.d3font`; последняя сессия восстанавливается при следующем запуске (файл `%APPDATA%\D3FontStudio\last.d3font`). Файлы можно перетаскивать в окно: шрифты (`.ttf`/`.otf`/`.ttc`), `.dat` для `placeAt`, таблицы `.map`/`.txt` и настройки `.d3font`. В окне показана эквивалентная команда для командной строки, есть кнопка «Копировать».
- **Исправления.** Для символов, заходящих левее начала координат, оригинал дополнительно прибавлял их левое смещение к `xSkip`, из-за чего на малых размерах после них оставался лишний пробел; это исправлено. Имя шрифта по-прежнему обрезается под формат DAT, но предупреждение и пределы теперь верные: 17 символов для заданного имени и 16 для имени, взятого из файла шрифта.
- **Совместимость сохранена.** Формат DAT (20548 байт, 256 позиций), имена текстур (`<имя>_<номер>_<размер>.tga/.dds`, `fontImage_<размер>.dat`), логика упаковки и все параметры командной строки v1.2 работают как раньше. Полученные шрифты проверены в Doom 3.
- **Исходный код.** Код стал намного компактнее оригинала: 11 файлов в `src\` вместо примерно 40, без библиотек и обёрток DevIL. Общее ядро используется и консольной, и графической версией.

### Состав комплекта

```
D3FontStudio.exe               графическая версия
ExportUnicodeFontToDoom3.exe   консольная версия (совместима с v1.2)
LICENSE                        текст лицензии GNU GPL v3
source\
  build.sh                     скрипт сборки (MSYS2 / MinGW-w64)
  src\core\                    общее ядро: растеризация FreeType, запись TGA/DDS/DAT, кодировки, переводы
  src\cli\                     консольный интерфейс
  src\gui\                     интерфейс Windows
  third_party\freetype-2.15.0\ исходники FreeType 2.15.0 (и его LICENSE.TXT)
```

### Требования

Windows 7 или новее, 32- или 64-разрядная. Обе программы 32-разрядные, собраны статически и не требуют дополнительных DLL или среды выполнения. Графический интерфейс учитывает масштабирование DPI.

### Как пользоваться D3 Font Studio

Интерфейс запускается на английском; язык выбирается в меню «Язык / Language» и запоминается. При первом запуске кодировка выбирается по языку интерфейса Windows (Windows-1251 для русского, Windows-1250 для польского, чешского и венгерского, иначе Windows-1252), папка вывода — `Документы\D3Fonts`, отмечены размеры 12, 24 и 48, включён вывод TGA.

**Вкладка «Шрифт и параметры»**

- **Файл** — исходный шрифт: введите путь, нажмите «Обзор…» или перетащите файл в окно. Ниже показано семейство шрифта и сколько символов выбранной кодировки в шрифте отсутствует.
- **Имя в игре** — имя шрифта в игре и начало имён текстур: латинские буквы, цифры и `_`, до 17 символов (16, если шрифту нужно 10 и более текстур). Для оригинальных шрифтов Doom 3 это, например, `bank` (BankGothic), `micro` (Microgramma) и `an` (Arial). Счётчик рядом с полем показывает длину; не поместившиеся символы заменяются на `_`.
- **Кодировка** — какие 256 символов Unicode займут 256 мест шрифта. Для русского Doom 3 используется Windows-1251; для The Dark Mod есть наборы `tdm-russian` и `tdm-latin` с позициями, принятыми в TDM.
- **Куда сохранить / Папка** — куда записывать результат. «Отдельная папка с именем шрифта»: `<папка>\<имя>\`. «В мод»: `<папка>\fonts\<язык>\<имя>\` и для DDS `dds\fonts\<язык>\<имя>\`, где `<папка>` — корень мода (для The Dark Mod — папка вашей миссии), а язык — папка, которую игра читает для этого языка (`english`, `russian`, `polish`, `czech`, `hungarian`, `french`, `german`, `italian`, `spanish`; можно ввести и другой).
- **Текстуры** — TGA и/или DDS, а также формат DDS: DXT3 (как в игре), DXT5 или RGBA.
- **Размеры** — по умолчанию отмечены 12, 24 и 48; можно добавить другие (4–200) через пробел или запятую.
- **glyphScale** — «48 / размер (как ждёт игра)» (по умолчанию в программе) или «наибольший / размер (как в оригинале)». При выбранных 48 pt это одно и то же.
- **Внешний вид и упаковка** — «Жирность» (−128…256 в 1/64 пикселя; >0 — толще, <0 — тоньше); «Отступ от края» (0–15 пустых пикселей сверху и слева каждой текстуры, например под свечение шрифта Mason); «Плотная упаковка (compact)» (плотнее укладывать символы; при 48 pt текстур примерно вдвое меньше); «Высокое разрешение (hirez)» (текстуры 512×512 с символами вдвое крупнее; размеры на экране не меняются); xOffsetFix (font — сдвинуть весь шрифт, по умолчанию; glyph — только проблемные символы; none — не исправлять); «Сдвиг как в старой версии» (для совместимости); «Без предупреждений о сдвиге»; «Сглаживание» (чёткое / мягкое).
- **Дополнительно** — «Номер первой текстуры» (`-startFileNumber`, чтобы дополнить существующий шрифт); `placeAt (DAT)` — экспериментально: взять положение символов из готового файла DAT (только один размер, обычно вместе с hirez). Кнопка «Взять имя и размер из DAT» берёт имя шрифта и размер в пунктах из выбранного файла DAT.

Всплывающие подсказки у элементов управления показывают, какой параметр командной строки соответствует каждой настройке.

**Вкладка «Таблица символов»**

Выберите кодировку или загрузите файл `.map`. Сетка показывает все 256 байтовых кодов. Щёлкните по ячейке, чтобы отредактировать её справа: введите символ или его шестнадцатеричный код Unicode и нажмите «Применить», либо уберите символ (Del) / верните его из кодировки. «Сохранить map…» записывает файл `.map` в формате Format A. Если таблица изменялась вручную, при создании шрифта она сохраняется как `<папка вывода>\<имя>.map`, и показанная в окне команда ссылается на этот файл.

**Вкладка «Предпросмотр»**

Нажмите «Предпросмотр» (или одноимённую кнопку внизу), чтобы построить предпросмотр с текущими настройками. Выберите размер; «Текст» показывает образец текста так, как его рисует игра (сам образец можно изменить в поле над областью просмотра), «Текстуры» — сгенерированные страницы. Можно выбрать масштаб 1×–4×, включить рамки, сменить фон (тёмный, светлый, клетки) и навести мышь на глиф на текстуре, чтобы увидеть его байтовый код, Unicode, размер, `top`, `xSkip` и имя текстуры. Красные рамки в тексте отмечают символы, которых нет в выбранной кодировке.

**Создание шрифта и добавление его в игру**

Нажмите «Создать шрифт» (внизу справа). Если в целевой папке уже есть этот шрифт, программа спросит подтверждение перед перезаписью. После экспорта она предложит открыть папку с результатом. Изменённая вручную таблица символов сохраняется рядом со шрифтом как `<имя>.map`.

- Структура для мода: `<корень мода>\fonts\<язык>\<имя>\fontImage_<размер>.dat` и файлы TGA, а DDS — в `<корень мода>\dds\fonts\<язык>\<имя>\`. В Doom 3 базовой папкой является `base\`, в The Dark Mod — папка миссии (или файл `.pk4` в ней).
- `.pk4` — это обычный zip-архив: упакуйте в него папки `fonts` и `dds`.
- Чтобы заменить оригинальный шрифт, укажите в «Имени в игре» имя его папки (в Doom 3: `an`, `bank`, `micro`) и папку языка, которую читает игра.
- Проверяйте результат в игре: предпросмотр повторяет раскладку движка, но не все его эффекты.

### Консольная версия

```
ExportUnicodeFontToDoom3.exe <файл шрифта> (-unicodeMap <файл> | -codepage <id>) [параметры]
```

Справку печатают `-help`, `-?` или `-h`. Переключатели могут начинаться с `-` или `/`. Примеры:

```
ExportUnicodeFontToDoom3.exe C:\fonts\Arial.ttf -codepage cp1251 -name an -textureFormat tga -textureFormat dds -out C:\game\base -modLayout russian
ExportUnicodeFontToDoom3.exe -listCodepages
```

| Параметр | Описание |
|---|---|
| `-size <pt>` | Размер в пунктах (4–200), можно повторять; по умолчанию 12, 24, 48. |
| `-name <name>` | Имя шрифта в игре и начало имён текстур (до 17 символов). |
| `-xOffsetFix <none\|glyph\|font>` | Как учитывать символы, заходящие левее начала; по умолчанию `font`. |
| `-textureFormat <tga\|dds>` | Формат текстур, можно повторять; по умолчанию `tga`. |
| `-noXOffsetWarnings` | Не выводить предупреждения о сдвиге по X. |
| `-unicodeMap <файл>` | Таблица символов в формате unicode.org «Format A». |
| `-startFileNumber <0..99>` | Номер первой текстуры. |
| `-awayFromEdge <0..15>` | Пустые пиксели сверху и слева каждой текстуры. |
| `-compact` | Плотная упаковка глифов. |
| `-hirez`, `-hires` | Текстуры 512×512 с глифами вдвое крупнее. |
| `-bolding <-128..256>` | Утолщение (>0) или утоньшение (<0) контуров в 1/64 пикселя. |
| `-placeAt <DAT>`, `-inPlace <DAT>` | Экспериментально: взять положение глифов из готового DAT. |
| `-codepage <id>` | **Новое.** Встроенная кодировка вместо `-unicodeMap`. |
| `-listCodepages` | **Новое.** Вывести список встроенных кодировок и выйти. |
| `-out <папка>` | **Новое.** Базовая папка вывода; по умолчанию текущая. |
| `-modLayout <язык>` | **Новое.** Запись в `fonts/<язык>/<имя>/` и `dds/fonts/<язык>/<имя>/`. |
| `-ddsFormat <dxt3\|dxt5\|rgba>` | **Новое.** Формат DDS; по умолчанию `dxt3`. |
| `-engineScale` | **Новое.** `glyphScale = 48 / размер`; по умолчанию наибольший размер / размер. |
| `-legacyXOffset` | **Новое.** Считать левые смещения по кодам 0–255, как старая программа. |
| `-lightHinting` | **Новое.** Более мягкие очертания букв. |

По умолчанию консольная версия, как и v1.2, пишет в текущую папку, выводит TGA и использует исходное правило `glyphScale`.

### Сборка из исходников

Понадобится MSYS2 с набором инструментов MinGW-w64 (скрипт по умолчанию использует 32-разрядный префикс `i686-w64-mingw32-`; для собственного `mingw32` из MSYS2 или другого префикса задайте `CROSS=`). Исходники FreeType 2.15.0 уже включены. В папке `source` выполните:

```
sh build.sh
```

Скрипт собирает статическую библиотеку FreeType и обе программы в `source\bin`. DevIL и другие сторонние библиотеки не нужны. Исходный код — обычный C++17 с Win32 API, поэтому его можно собрать и другим компилятором (скрипт — эталонная сборка); файлов проекта Visual Studio в комплекте нет.

### Авторы и лицензия

- ExportFontToDoom3 © Грант Дэвис (Grant Davies), 2005.
- ExportUnicodeFontToDoom3 v1.2 — Geep, The Dark Mod, 2025–2026; на основе ExportFontToDoom3All256 и работы Crispy и других участников TDM. Распространялся под открытой лицензией The Dark Mod (GPLv3 или более поздней версии).
- FreeType 2.15.0 © The FreeType Project (www.freetype.org); см. `source\third_party\freetype-2.15.0\LICENSE.TXT`. Portions of this software are copyright © 2026 The FreeType Project (www.freetype.org). All rights reserved.
- D3 Font Studio распространяется под лицензией GNU General Public License версии 3 или любой более поздней версии (GPL-3.0-or-later); полный текст — в файле `LICENSE`.

---

## Polski

D3 Font Studio konwertuje czcionki TrueType/OpenType (`.ttf`, `.otf`, `.ttc`) na format bitmapowych czcionek gry Doom 3 (2004) i The Dark Mod: plik opisu `.dat` oraz strony tekstur `.tga`/`.dds`. To przeprojektowana wersja konsolowego programu **ExportUnicodeFontToDoom3 v1.2** autorstwa Geepa (The Dark Mod), który z kolei wywodzi się z **ExportFontToDoom3** Granta Daviesa (2005).

Pakiet zawiera dwa programy zbudowane z tego samego rdzenia:

- **D3FontStudio.exe** — wersja graficzna (Windows, wersja 1.2);
- **ExportUnicodeFontToDoom3.exe** — wersja konsolowa (nagłówek v2.0), zgodna z v1.2 pod względem parametrów wiersza poleceń i rozszerzona o nowe opcje.

### Co się zmieniło w stosunku do oryginalnej wersji v1.2

- **Żadnych zewnętrznych bibliotek DLL.** Oryginał wymagał obok pliku exe bibliotek `DevIL.dll`, `ILU.dll` i `ILUT.dll` (DevIL 1.6.7). DevIL nie jest już używany: pliki TGA, DDS i DAT program zapisuje sam. FreeType jest dołączony statycznie, a same programy również są zbudowane statycznie, więc każdy z nich to jeden plik `.exe`, który nie potrzebuje dodatkowych DLL ani środowiska uruchomieniowego.
- **FreeType 2.15.0 zamiast 2.2.1.** Glify są rasteryzowane przez aktualną wersję FreeType, więc piksele i metryki glifów różnią się od starego programu (na korzyść). Dla czcionek TrueType używany jest własny auto-hinter FreeType: stara wersja mogła gubić kropki nad „i” i „j” przy rozmiarze 12 pt w czcionkach takich jak Microgramma. Nowa opcja „Wygładzanie” pozwala wybrać „ostre” wyrównane do pikseli krawędzie (domyślnie, zalecane) albo „miękkie” (light hinting), które wierniej podąża za konturami czcionki.
- **Interfejs graficzny.** Trzy zakładki: czcionka i opcje, tabela znaków, podgląd. Interfejs jest przetłumaczony na 9 języków (polski, rosyjski, angielski, czeski, węgierski, francuski, niemiecki, włoski, hiszpański); domyślnie wybrany jest angielski. Komunikaty wersji konsolowej pozostają w języku angielskim.
- **Wbudowane strony kodowe.** Zewnętrzny plik `unicodeMap` nie jest już wymagany: wbudowano 17 kodowań (Windows-1250/1251/1252/1253/1254/1257, ISO-8859-1/2/5/9/15/16, KOI8-R, KOI8-U, CP866 oraz dwa zestawy dla The Dark Mod: `tdm-latin` i `tdm-russian`). Plik `unicodeMap` w formacie „Format A” z unicode.org nadal można wczytać, a tabelę znaków można edytować bezpośrednio w programie.
- **Edytor tabeli znaków.** Wszystkie 256 komórek pokazano w siatce: białe — znak jest w czcionce, czerwone — brak znaku w czcionce, żółte — zmienione ręcznie, szare — nieużywane. Dla wybranej komórki można podać znak lub jego szesnastkowy kod Unicode, usunąć znak lub przywrócić go z kodowania. Tabelę można wczytać i zapisać jako plik `.map` (Format A). Jeśli tabela była zmieniana ręcznie, przy tworzeniu czcionki zostaje automatycznie zapisana obok czcionki.
- **Podgląd.** Zakładka „Podgląd” pokazuje tekst wybraną czcionką i rozmiarem tak, jak układa go silnik gry, albo wygenerowane strony tekstur. Można zmieniać powiększenie (1×–4×), włączyć ramki glifów, zmienić tło, a po najechaniu myszą na glif na teksturze zobaczyć jego metryki i współrzędne. Tekst próbki można edytować. Podgląd odwzorowuje układ silnika, ale nie wszystkie jego efekty (np. poświatę).
- **Opcje DDS.** Pliki DDS można zapisywać w DXT3 (domyślnie — format oryginalnych czcionek gry), DXT5 (nieco płynniejsze krawędzie liter) lub nieskompresowanym RGBA (bezstratnie, czterokrotnie większe). Zapisywany jest pełny łańcuch mipmap.
- **Układ dla moda.** Wynik można zapisać w osobnym folderze o nazwie czcionki albo bezpośrednio w strukturze moda: `fonts/<język>/<nazwa>/` dla DAT i TGA oraz `dds/fonts/<język>/<nazwa>/` dla DDS.
- **Ustawienia, przeciąganie, wiersz poleceń.** Ustawienia można zapisywać i wczytywać z pliku `.d3font`; ostatnia sesja jest przywracana przy następnym uruchomieniu (`%APPDATA%\D3FontStudio\last.d3font`). Pliki można przeciągać do okna: czcionki (`.ttf`/`.otf`/`.ttc`), plik `.dat` dla `placeAt`, tabele `.map`/`.txt` i ustawienia `.d3font`. Okno pokazuje równoważne polecenie konsolowe dla bieżących ustawień i ma przycisk „Kopiuj”.
- **Poprawki.** Dla znaków wychodzących na lewo od początku układu oryginał dodawał ich przesunięcie w lewo również do `xSkip`, co przy małych rozmiarach zostawiało po nich dodatkową lukę; zostało to poprawione. Nazwa czcionki jest nadal skracana, aby zmieścić się w DAT, ale ostrzeżenie i limity są teraz poprawne (17 znaków dla podanej nazwy, 16 dla nazwy wziętej z pliku czcionki).
- **Zachowana zgodność.** Format DAT (20548 bajtów, 256 pozycji), nazwy tekstur (`<nazwa>_<strona>_<rozmiar>.tga/.dds`, `fontImage_<rozmiar>.dat`), logika pakowania i wszystkie parametry wiersza poleceń v1.2 działają tak jak wcześniej. Wynik sprawdzono w grze Doom 3.
- **Kod źródłowy.** Kod jest znacznie mniejszy od oryginału: 11 plików w `src\` zamiast około 40, bez bibliotek i nakładek DevIL. Z jednego wspólnego rdzenia korzysta zarówno wersja konsolowa, jak i graficzna.

### Zawartość pakietu

```
D3FontStudio.exe               wersja graficzna
ExportUnicodeFontToDoom3.exe   wersja konsolowa (zgodna z v1.2)
LICENSE                        tekst licencji GNU GPL v3
source\
  build.sh                     skrypt budowania (MSYS2 / MinGW-w64)
  src\core\                    wspólny rdzeń: rasteryzacja FreeType, zapis TGA/DDS/DAT, strony kodowe, tłumaczenia
  src\cli\                     interfejs konsolowy
  src\gui\                     interfejs Windows
  third_party\freetype-2.15.0\ źródła FreeType 2.15.0 (z plikiem LICENSE.TXT)
```

### Wymagania

Windows 7 lub nowszy, 32- i 64-bitowy. Oba programy są 32-bitowe, połączone statycznie i nie wymagają dodatkowych bibliotek DLL ani środowiska uruchomieniowego. Interfejs graficzny uwzględnia skalowanie DPI.

### Jak używać D3 Font Studio

Interfejs startuje po angielsku; język wybiera się w menu „Język / Language” i jest zapamiętywany. Przy pierwszym uruchomieniu strona kodowa zależy od języka interfejsu Windows (Windows-1251 dla rosyjskiego, Windows-1250 dla polskiego, czeskiego i węgierskiego, w pozostałych przypadkach Windows-1252), folder wyjściowy to `Dokumenty\D3Fonts`, zaznaczone są rozmiary 12, 24 i 48, włączone jest wyjście TGA.

**Zakładka „Czcionka i opcje”**

- **Plik** — czcionka źródłowa: wpisz ścieżkę, naciśnij „Przeglądaj…” lub przeciągnij plik do okna. Poniżej widać rodzinę czcionki oraz ile znaków wybranej strony kodowej brakuje w czcionce.
- **Nazwa w grze** — nazwa czcionki w grze i początek nazw tekstur: litery łacińskie, cyfry i `_`, do 17 znaków (16, jeśli czcionka potrzebuje 10 lub więcej tekstur). Dla oryginalnych czcionek Doom 3 to np. `bank` (BankGothic), `micro` (Microgramma) i `an` (Arial). Licznik obok pola pokazuje długość; znaki, które się nie mieszczą, są zastępowane przez `_`.
- **Kodowanie** — które 256 znaków Unicode zajmie 256 miejsc czcionki. Dla rosyjskiego Doom 3 służy Windows-1251; dla The Dark Mod są zestawy `tdm-russian` i `tdm-latin` z pozycjami przyjętymi w TDM.
- **Zapis / Folder** — gdzie zapisać wynik. „Osobny folder z nazwą czcionki”: `<folder>\<nazwa>\`. „Do moda”: `<folder>\fonts\<język>\<nazwa>\` oraz dla DDS `dds\fonts\<język>\<nazwa>\`, gdzie `<folder>` to katalog główny moda (w The Dark Mod — folder misji), a język to folder, który gra czyta dla tego języka (`english`, `russian`, `polish`, `czech`, `hungarian`, `french`, `german`, `italian`, `spanish`; można też wpisać inny).
- **Tekstury** — TGA i/lub DDS oraz format DDS: DXT3 (jak w grze), DXT5 lub RGBA.
- **Rozmiary** — domyślnie zaznaczone 12, 24 i 48; inne (4–200) można dodać, oddzielając spacjami lub przecinkami.
- **glyphScale** — „48 / rozmiar (tego oczekuje gra)” (domyślnie w programie) albo „największy / rozmiar (jak w oryginale)”. Przy wybranym 48 pt to to samo.
- **Wygląd i pakowanie** — „Pogrubienie” (−128…256 w 1/64 piksela; >0 — grubsze, <0 — cieńsze); „Margines” (0–15 pustych pikseli u góry i z lewej strony każdej tekstury, np. na poświatę czcionki Mason); „Ciasne pakowanie (compact)” (ciaśniejsze układanie znaków; przy 48 pt mniej więcej o połowę mniej tekstur); „Wysoka rozdzielczość (hirez)” (tekstury 512×512 ze znakami dwukrotnie większymi; wymiary na ekranie bez zmian); xOffsetFix (font — przesuń całą czcionkę, domyślnie; glyph — tylko problematyczne znaki; none — bez poprawki); „Przesunięcia jak w starym” (dla zgodności); „Bez ostrzeżeń o przesunięciu”; „Wygładzanie” (ostre / miękkie).
- **Zaawansowane** — „Numer pierwszej tekstury” (`-startFileNumber`, do uzupełniania istniejącej czcionki); `placeAt (DAT)` — eksperymentalnie: weź położenie znaków z gotowego pliku DAT (tylko jeden rozmiar, zwykle z hirez). Przycisk „Weź nazwę i rozmiar z DAT” pobiera nazwę czcionki i rozmiar w punktach z wybranego pliku DAT.

Podpowiedzi przy elementach sterujących pokazują odpowiednik każdej opcji w wierszu poleceń.

**Zakładka „Tabela znaków”**

Wybierz kodowanie lub wczytaj plik `.map`. Siatka pokazuje wszystkie 256 kodów bajtowych. Kliknij komórkę, aby edytować ją po prawej: wpisz znak lub jego szesnastkowy kod Unicode i naciśnij „Zastosuj” albo usuń znak (Del) / przywróć go z kodowania. „Zapisz map…” zapisuje plik `.map` w formacie Format A. Jeśli tabela była edytowana ręcznie, przy tworzeniu czcionki zostaje zapisana jako `<folder wyjściowy>\<nazwa>.map`, a pokazane w oknie polecenie odwołuje się do tego pliku.

**Zakładka „Podgląd”**

Naciśnij „Podgląd” (lub przycisk Podgląd na dole), aby zbudować podgląd z bieżącymi ustawieniami. Wybierz rozmiar; „Tekst” pokazuje próbkę tekstu tak, jak rysuje ją gra (próbkę można zmienić w polu nad obszarem podglądu), „Tekstury” — wygenerowane strony. Można wybrać powiększenie 1×–4×, włączyć ramki, zmienić tło (ciemne, jasne, szachownica) i najechać myszą na glif na teksturze, aby zobaczyć jego kod bajtowy, Unicode, rozmiar, `top`, `xSkip` i nazwę tekstury. Czerwone ramki w tekście oznaczają znaki, których nie ma w wybranej stronie kodowej.

**Tworzenie czcionki i dodawanie jej do gry**

Naciśnij „Utwórz czcionkę” (na dole po prawej). Jeśli w folderze docelowym jest już ta czcionka, program zapyta przed nadpisaniem. Po eksporcie zaproponuje otwarcie folderu wynikowego. Zmieniona ręcznie tabela znaków jest zapisywana obok czcionki jako `<nazwa>.map`.

- Struktura moda: `<katalog moda>\fonts\<język>\<nazwa>\fontImage_<rozmiar>.dat` i pliki TGA, a DDS w `<katalog moda>\dds\fonts\<język>\<nazwa>\`. W Doom 3 katalogiem bazowym jest `base\`, w The Dark Mod — folder misji (lub plik `.pk4` w nim).
- `.pk4` to zwykłe archiwum zip: spakuj do niego foldery `fonts` i `dds`.
- Aby zastąpić oryginalną czcionkę, wpisz w „Nazwie w grze” nazwę jej folderu (w Doom 3: `an`, `bank`, `micro`) i folder języka, który czyta gra.
- Sprawdzaj wynik w grze: podgląd odwzorowuje układ silnika, ale nie wszystkie jego efekty.

### Wersja konsolowa

```
ExportUnicodeFontToDoom3.exe <plik czcionki> (-unicodeMap <plik> | -codepage <id>) [opcje]
```

Pomoc wypisują `-help`, `-?` lub `-h`. Przełączniki mogą zaczynać się od `-` lub `/`. Przykłady:

```
ExportUnicodeFontToDoom3.exe C:\fonts\Arial.ttf -codepage cp1251 -name an -textureFormat tga -textureFormat dds -out C:\game\base -modLayout russian
ExportUnicodeFontToDoom3.exe -listCodepages
```

| Opcja | Opis |
|---|---|
| `-size <pt>` | Rozmiar w punktach (4–200), można powtarzać; domyślnie 12, 24, 48. |
| `-name <name>` | Nazwa czcionki w grze i początek nazw tekstur (do 17 znaków). |
| `-xOffsetFix <none\|glyph\|font>` | Jak traktować znaki wychodzące na lewo od początku; domyślnie `font`. |
| `-textureFormat <tga\|dds>` | Format tekstur, można powtarzać; domyślnie `tga`. |
| `-noXOffsetWarnings` | Nie wypisuj ostrzeżeń o przesunięciu w osi X. |
| `-unicodeMap <plik>` | Tabela znaków w formacie unicode.org „Format A”. |
| `-startFileNumber <0..99>` | Numer pierwszej tekstury. |
| `-awayFromEdge <0..15>` | Puste piksele u góry i z lewej strony każdej tekstury. |
| `-compact` | Ciasne pakowanie glifów. |
| `-hirez`, `-hires` | Tekstury 512×512 z glifami dwukrotnie większymi. |
| `-bolding <-128..256>` | Pogrubienie (>0) lub pocienienie (<0) konturów w 1/64 piksela. |
| `-placeAt <DAT>`, `-inPlace <DAT>` | Eksperymentalnie: weź położenie glifów z gotowego DAT. |
| `-codepage <id>` | **Nowe.** Wbudowana strona kodowa zamiast `-unicodeMap`. |
| `-listCodepages` | **Nowe.** Wypisz wbudowane strony kodowe i zakończ. |
| `-out <folder>` | **Nowe.** Bazowy folder wyjściowy; domyślnie bieżący. |
| `-modLayout <język>` | **Nowe.** Zapis do `fonts/<język>/<nazwa>/` i `dds/fonts/<język>/<nazwa>/`. |
| `-ddsFormat <dxt3\|dxt5\|rgba>` | **Nowe.** Format DDS; domyślnie `dxt3`. |
| `-engineScale` | **Nowe.** `glyphScale = 48 / rozmiar`; domyślnie największy rozmiar / rozmiar. |
| `-legacyXOffset` | **Nowe.** Licz lewe przesunięcia po kodach 0–255, jak stary program. |
| `-lightHinting` | **Nowe.** Miększe kształty liter. |

Domyślnie wersja konsolowa, podobnie jak v1.2, zapisuje w bieżącym folderze, wypisuje TGA i używa oryginalnej reguły `glyphScale`.

### Budowanie ze źródeł

Potrzebny jest MSYS2 z zestawem narzędzi MinGW-w64 (skrypt domyślnie używa 32-bitowego prefiksu `i686-w64-mingw32-`; dla własnego `mingw32` z MSYS2 lub innego prefiksu ustaw `CROSS=`). Źródła FreeType 2.15.0 są już dołączone. W folderze `source` uruchom:

```
sh build.sh
```

Skrypt kompiluje statyczną bibliotekę FreeType i oba programy do `source\bin`. DevIL ani inne biblioteki zewnętrzne nie są potrzebne. Kod to zwykły C++17 z API Win32, więc można go skompilować także innym kompilatorem (skrypt to wzorcowa kompilacja); plików projektu Visual Studio nie dołączono.

### Autorzy i licencja

- ExportFontToDoom3 © Grant Davies, 2005.
- ExportUnicodeFontToDoom3 v1.2 — Geep, The Dark Mod, 2025–2026; na podstawie ExportFontToDoom3All256 oraz pracy Crispy'ego i innych uczestników TDM. Rozpowszechniany na otwartej licencji The Dark Mod (GPLv3 lub późniejszej).
- FreeType 2.15.0 © The FreeType Project (www.freetype.org); zob. `source\third_party\freetype-2.15.0\LICENSE.TXT`. Portions of this software are copyright © 2026 The FreeType Project (www.freetype.org). All rights reserved.
- D3 Font Studio jest rozpowszechniany na licencji GNU General Public License w wersji 3 lub późniejszej (GPL-3.0-or-later); pełny tekst znajduje się w pliku `LICENSE`.

---

## Čeština

D3 Font Studio převádí písma TrueType/OpenType (`.ttf`, `.otf`, `.ttc`) do bitmapového formátu písem hry Doom 3 (2004) a The Dark Mod: popisný soubor `.dat` a texturové stránky `.tga`/`.dds`. Jde o přepracovanou verzi konzolového nástroje **ExportUnicodeFontToDoom3 v1.2** od Geepa (The Dark Mod), který navazuje na **ExportFontToDoom3** Granta Daviese (2005).

Balíček obsahuje dva programy sestavené ze stejného jádra:

- **D3FontStudio.exe** — grafická verze (Windows, verze 1.2);
- **ExportUnicodeFontToDoom3.exe** — konzolová verze (v záhlaví v2.0), kompatibilní s v1.2 v parametrech příkazového řádku a rozšířená o nové možnosti.

### Co je jinak oproti originální v1.2

- **Žádné externí knihovny DLL.** Originál potřeboval vedle exe soubory `DevIL.dll`, `ILU.dll` a `ILUT.dll` (DevIL 1.6.7). DevIL se již nepoužívá: soubory TGA, DDS a DAT program zapisuje sám. FreeType je přilinkován staticky a i samotné programy jsou sestaveny staticky, takže každý z nich je jediný soubor `.exe`, který nepotřebuje další DLL ani runtime.
- **FreeType 2.15.0 místo 2.2.1.** Glyfy rasterizuje aktuální FreeType, takže pixely a metriky glyfů se od starého nástroje liší (k lepšímu). U písem TrueType se používá vlastní auto-hinter FreeType: stará verze mohla při velikosti 12 pt ztrácet tečky nad „i“ a „j“ u písem jako Microgramma. Nová volba „Vyhlazení“ umožňuje zvolit „ostré“ zarovnání k pixelům (výchozí, doporučeno) nebo měkčí „jemné“ vyhlazení (light hinting), které věrněji sleduje obrysy písma.
- **Grafické rozhraní.** Tři karty: písmo a volby, tabulka znaků a náhled. Rozhraní je přeloženo do 9 jazyků (čeština, ruština, angličtina, polština, maďarština, francouzština, němčina, italština, španělština); výchozí je angličtina. Hlášení konzolové verze zůstávají v angličtině.
- **Vestavěné znakové sady.** Externí soubor `unicodeMap` už není nutný: vestavěno je 17 kódování (Windows-1250/1251/1252/1253/1254/1257, ISO-8859-1/2/5/9/15/16, KOI8-R, KOI8-U, CP866 a dvě sady pro The Dark Mod: `tdm-latin` a `tdm-russian`). Soubor `unicodeMap` ve formátu „Format A“ z unicode.org lze stále načíst a tabulku znaků lze upravovat přímo v programu.
- **Editor tabulky znaků.** Všech 256 pozic je zobrazeno v mřížce: bílé — znak je v písmu, červené — znak v písmu chybí, žluté — ručně změněno, šedé — nepoužito. U vybrané buňky lze zadat znak nebo jeho hexadecimální kód Unicode, znak odebrat nebo obnovit z kódování. Tabulku lze načíst a uložit jako soubor `.map` (Format A). Pokud byla tabulka upravena ručně, při vytvoření písma se automaticky uloží vedle písma.
- **Náhled.** Karta „Náhled“ vykreslí ukázkový text zvoleným písmem a velikostí tak, jak ho skládá engine hry, nebo ukáže vygenerované texturové stránky. Lze měnit přiblížení (1×–4×), zapnout rámečky glyfů, změnit pozadí a po najetí myší na glyf na textuře zobrazit jeho metriky a souřadnice. Ukázkový text lze upravit. Náhled napodobuje rozvržení enginu, ale ne všechny jeho efekty (např. záři).
- **Možnosti DDS.** Soubory DDS lze ukládat jako DXT3 (výchozí — formát původních písem hry), DXT5 (o něco hladší okraje písmen) nebo nekomprimované RGBA (bezeztrátově, čtyřikrát větší). Zapisuje se celý řetězec mipmap.
- **Rozvržení pro mod.** Výsledek lze uložit do samostatné složky s názvem písma, nebo přímo do struktury modu: `fonts/<jazyk>/<název>/` pro DAT a TGA a `dds/fonts/<jazyk>/<název>/` pro DDS.
- **Nastavení, přetahování, příkazový řádek.** Nastavení lze ukládat a načítat v souboru `.d3font`; poslední sezení se obnoví při dalším spuštění (`%APPDATA%\D3FontStudio\last.d3font`). Do okna lze přetáhnout soubory: písma (`.ttf`/`.otf`/`.ttc`), `.dat` pro `placeAt`, tabulky `.map`/`.txt` a nastavení `.d3font`. Okno zobrazuje odpovídající konzolový příkaz pro aktuální nastavení a má tlačítko „Kopírovat“.
- **Opravy.** U znaků přesahujících vlevo od počátku originál přičítal jejich levý posun i k `xSkip`, což v malých velikostech nechávalo za nimi zbytečnou mezeru; to je opraveno. Název písma se stále zkracuje, aby se vešel do DAT, ale varování a limity jsou nyní správné (17 znaků pro zadaný název, 16 pro název převzatý ze souboru písma).
- **Zachovaná kompatibilita.** Formát DAT (20548 bajtů, 256 pozic), jména textur (`<název>_<stránka>_<velikost>.tga/.dds`, `fontImage_<velikost>.dat`), logika balení i všechny parametry příkazového řádku v1.2 fungují jako dříve. Výsledek byl ověřen ve hře Doom 3.
- **Zdrojový kód.** Kód je výrazně menší než originál: 11 souborů v `src\` místo asi 40, bez knihoven a obalů DevIL. Jedno společné jádro používá konzolová i grafická verze.

### Obsah balíčku

```
D3FontStudio.exe               grafická verze
ExportUnicodeFontToDoom3.exe   konzolová verze (kompatibilní s v1.2)
LICENSE                        text licence GNU GPL v3
source\
  build.sh                     skript pro sestavení (MSYS2 / MinGW-w64)
  src\core\                    společné jádro: rasterizace FreeType, zápis TGA/DDS/DAT, znakové sady, překlady
  src\cli\                     konzolové rozhraní
  src\gui\                     rozhraní Windows
  third_party\freetype-2.15.0\ zdrojové kódy FreeType 2.15.0 (s LICENSE.TXT)
```

### Požadavky

Windows 7 nebo novější, 32- i 64bitový. Oba programy jsou 32bitové, staticky linkované a nevyžadují další DLL ani runtime. Grafické rozhraní respektuje škálování DPI.

### Jak používat D3 Font Studio

Rozhraní se spustí v angličtině; jazyk se volí v menu „Jazyk / Language“ a pamatuje se. Při prvním spuštění se znaková sada řídí jazykem rozhraní Windows (Windows-1251 pro ruštinu, Windows-1250 pro polštinu, češtinu a maďarštinu, jinak Windows-1252), výstupní složka je `Dokumenty\D3Fonts`, zaškrtnuté jsou velikosti 12, 24 a 48 a zapnutý je výstup TGA.

**Karta „Písmo a volby“**

- **Soubor** — zdrojové písmo: zadejte cestu, stiskněte „Procházet…“ nebo přetáhněte soubor do okna. Pod ním je uvedena rodina písma a kolik znaků zvolené znakové sady v písmu chybí.
- **Název ve hře** — název písma ve hře a začátek názvů textur: latinská písmena, číslice a `_`, nejvýše 17 znaků (16, pokud písmo potřebuje 10 a více textur). Pro původní písma Doom 3 to jsou např. `bank` (BankGothic), `micro` (Microgramma) a `an` (Arial). Počítadlo vedle pole ukazuje délku; znaky, které se nevejdou, se nahradí `_`.
- **Kódování** — které 256 znaků Unicode obsadí 256 pozic písma. Pro ruské Doom 3 se používá Windows-1251; pro The Dark Mod jsou sady `tdm-russian` a `tdm-latin` s pozicemi podle TDM.
- **Výstup / Složka** — kam se má výsledek uložit. „Samostatná složka s názvem písma“: `<složka>\<název>\`. „Do modu“: `<složka>\fonts\<jazyk>\<název>\` a pro DDS `dds\fonts\<jazyk>\<název>\`, kde `<složka>` je kořen modu (u The Dark Mod složka vaší mise) a jazyk je složka, kterou hra čte pro daný jazyk (`english`, `russian`, `polish`, `czech`, `hungarian`, `french`, `german`, `italian`, `spanish`; lze zadat i jinou).
- **Textury** — TGA a/nebo DDS a formát DDS: DXT3 (jako ve hře), DXT5 nebo RGBA.
- **Velikosti** — ve výchozím stavu jsou zaškrtnuté 12, 24 a 48; další (4–200) lze přidat oddělené mezerou nebo čárkou.
- **glyphScale** — „48 / velikost (jak čeká hra)“ (výchozí v programu) nebo „největší / velikost (jako originál)“. Při zvolených 48 pt je to totéž.
- **Vzhled a balení** — „Tučnost“ (−128…256 v 1/64 pixelu; >0 tlustší, <0 tenčí); „Okraj“ (0–15 prázdných pixelů nahoře a vlevo na každé textuře, např. pro záři písma Mason); „Těsné balení (compact)“ (těsnější skládání znaků; při 48 pt zhruba polovina textur); „Vysoké rozlišení (hirez)“ (textury 512×512 s glyfy dvojnásobné velikosti; míry na obrazovce se nemění); xOffsetFix (font — posunout celé písmo, výchozí; glyph — jen problémové znaky; none — bez opravy); „Posuny jako starý nástroj“ (pro kompatibilitu); „Bez varování o posunu“; „Vyhlazení“ (ostré / jemné).
- **Pokročilé** — „Číslo první textury“ (`-startFileNumber`, k doplnění existujícího písma); `placeAt (DAT)` — experimentální: převzít pozice znaků z existujícího souboru DAT (jen jedna velikost, obvykle s hirez). Tlačítko „Převzít název a velikost z DAT“ převezme název písma a velikost v bodech ze zvoleného souboru DAT.

Popisky (tooltips) u prvků ovládání ukazují ekvivalent každé volby v příkazovém řádku.

**Karta „Tabulka znaků“**

Zvolte kódování nebo načtěte soubor `.map`. Mřížka zobrazuje všech 256 bajtových kódů. Klikněte na buňku a upravte ji vpravo: zadejte znak nebo jeho hexadecimální kód Unicode a stiskněte „Použít“, případně znak odeberte (Del) / obnovte z kódování. „Uložit map…“ zapíše soubor `.map` ve formátu Format A. Pokud byla tabulka upravena ručně, při vytvoření písma se uloží jako `<výstupní složka>\<název>.map` a příkaz zobrazený v okně na tento soubor odkazuje.

**Karta „Náhled“**

Stiskněte „Náhled“ (nebo tlačítko Náhled dole) a vytvořte náhled s aktuálním nastavením. Zvolte velikost; „Text“ ukazuje ukázkový text tak, jak ho kreslí hra (ukázku lze upravit v poli nad plátnem), „Textury“ ukazují vygenerované stránky. Lze zvolit přiblížení 1×–4×, zapnout rámečky, změnit pozadí (tmavé, světlé, šachovnice) a najet myší na glyf na textuře, čímž se zobrazí jeho bajtový kód, Unicode, velikost, `top`, `xSkip` a název textury. Červené rámečky v textu označují znaky, které ve zvolené znakové sadě nejsou.

**Vytvoření písma a přidání do hry**

Stiskněte „Vytvořit písmo“ (vpravo dole). Pokud cílová složka už toto písmo obsahuje, program se před přepsáním zeptá. Po exportu nabídne otevření výstupní složky. Ručně upravená tabulka znaků se uloží vedle písma jako `<název>.map`.

- Struktura modu: `<kořen modu>\fonts\<jazyk>\<název>\fontImage_<velikost>.dat` a soubory TGA, DDS v `<kořen modu>\dds\fonts\<jazyk>\<název>\`. V Doom 3 je základní složkou `base\`, v The Dark Mod složka mise (nebo soubor `.pk4` v ní).
- `.pk4` je běžný archiv zip: zabalte do něj složky `fonts` a `dds`.
- Pro nahrazení původního písma zadejte jako „Název ve hře“ název jeho složky (v Doom 3: `an`, `bank`, `micro`) a složku jazyka, kterou hra čte.
- Výsledek ověřte ve hře: náhled napodobuje rozvržení enginu, ale ne všechny jeho efekty.

### Konzolová verze

```
ExportUnicodeFontToDoom3.exe <soubor písma> (-unicodeMap <soubor> | -codepage <id>) [parametry]
```

Nápovědu vypíšou `-help`, `-?` nebo `-h`. Přepínače mohou začínat `-` nebo `/`. Příklady:

```
ExportUnicodeFontToDoom3.exe C:\fonts\Arial.ttf -codepage cp1251 -name an -textureFormat tga -textureFormat dds -out C:\game\base -modLayout russian
ExportUnicodeFontToDoom3.exe -listCodepages
```

| Parametr | Popis |
|---|---|
| `-size <pt>` | Velikost v bodech (4–200), lze opakovat; výchozí 12, 24, 48. |
| `-name <name>` | Název písma ve hře a začátek názvů textur (nejvýše 17 znaků). |
| `-xOffsetFix <none\|glyph\|font>` | Jak naložit se znaky přesahujícími vlevo před počátek; výchozí `font`. |
| `-textureFormat <tga\|dds>` | Formát textur, lze opakovat; výchozí `tga`. |
| `-noXOffsetWarnings` | Nevypisovat varování o posunu po X. |
| `-unicodeMap <soubor>` | Tabulka znaků ve formátu unicode.org „Format A“. |
| `-startFileNumber <0..99>` | Číslo první textury. |
| `-awayFromEdge <0..15>` | Prázdné pixely nahoře a vlevo na každé textuře. |
| `-compact` | Těsné balení glyfů. |
| `-hirez`, `-hires` | Textury 512×512 s glyfy dvojnásobné velikosti. |
| `-bolding <-128..256>` | Ztučnění (>0) nebo ztenčení (<0) obrysů v 1/64 pixelu. |
| `-placeAt <DAT>`, `-inPlace <DAT>` | Experimentální: převzít pozice glyfů z existujícího DAT. |
| `-codepage <id>` | **Nové.** Vestavěné kódování místo `-unicodeMap`. |
| `-listCodepages` | **Nové.** Vypsat vestavěná kódování a skončit. |
| `-out <složka>` | **Nové.** Základní výstupní složka; výchozí je aktuální. |
| `-modLayout <jazyk>` | **Nové.** Zápis do `fonts/<jazyk>/<název>/` a `dds/fonts/<jazyk>/<název>/`. |
| `-ddsFormat <dxt3\|dxt5\|rgba>` | **Nové.** Formát DDS; výchozí `dxt3`. |
| `-engineScale` | **Nové.** `glyphScale = 48 / velikost`; výchozí je největší velikost / velikost. |
| `-legacyXOffset` | **Nové.** Měřit levé posuny na kódech 0–255 jako starý nástroj. |
| `-lightHinting` | **Nové.** Měkčí tvary písmen. |

Konzolová verze stejně jako v1.2 ve výchozím stavu zapisuje do aktuální složky, vytváří TGA a používá původní pravidlo `glyphScale`.

### Sestavení ze zdrojů

Potřebujete MSYS2 s nástroji MinGW-w64 (skript ve výchozím stavu používá 32bitový prefix `i686-w64-mingw32-`; pro vlastní `mingw32` z MSYS2 nebo jiný prefix nastavte `CROSS=`). Zdrojové kódy FreeType 2.15.0 jsou již přiloženy. Ve složce `source` spusťte:

```
sh build.sh
```

Skript sestaví statickou knihovnu FreeType a oba programy do `source\bin`. DevIL ani jiné knihovny třetích stran nejsou potřeba. Zdrojový kód je běžné C++17 s Win32 API, lze ho tedy sestavit i jiným překladačem (skript je referenční sestavení); soubory projektu Visual Studio nejsou přiloženy.

### Autoři a licence

- ExportFontToDoom3 © Grant Davies, 2005.
- ExportUnicodeFontToDoom3 v1.2 — Geep, The Dark Mod, 2025–2026; na základě ExportFontToDoom3All256 a práce Crispyho a dalších přispěvatelů TDM. Šířeno pod open-source licencí The Dark Mod (GPLv3 nebo novější).
- FreeType 2.15.0 © The FreeType Project (www.freetype.org); viz `source\third_party\freetype-2.15.0\LICENSE.TXT`. Portions of this software are copyright © 2026 The FreeType Project (www.freetype.org). All rights reserved.
- D3 Font Studio je šířeno pod licencí GNU General Public License verze 3 nebo novější (GPL-3.0-or-later); úplný text je v souboru `LICENSE`.

---

## Magyar

A D3 Font Studio TrueType/OpenType betűtípusokat (`.ttf`, `.otf`, `.ttc`) alakít át a Doom 3 (2004) és a The Dark Mod bitmapos betűtípusformátumára: `.dat` leírófájlt és `.tga`/`.dds` textúralapokat készít. A **ExportUnicodeFontToDoom3 v1.2** konzolos program (Geep, The Dark Mod) újratervezett változata, amely a **ExportFontToDoom3** (Grant Davies, 2005) programon alapul.

A csomag két, közös magból fordított programot tartalmaz:

- **D3FontStudio.exe** — grafikus változat (Windows, 1.2-es verzió);
- **ExportUnicodeFontToDoom3.exe** — konzolos változat (fejlécében v2.0), a v1.2 parancssori paramétereivel kompatibilis, új lehetőségekkel bővítve.

### Mi változott az eredeti v1.2-höz képest

- **Nincs külső DLL.** Az eredetihez az exe mellé `DevIL.dll`, `ILU.dll` és `ILUT.dll` (DevIL 1.6.7) kellett. A DevIL már nem használatos: a TGA-, DDS- és DAT-fájlokat maga a program írja. A FreeType statikusan van hozzákapcsolva, és maguk a programok is statikusan készülnek, így mindegyik egyetlen `.exe` fájl, amelyhez nem kell semmilyen további DLL vagy futtatókörnyezet.
- **FreeType 2.15.0 a 2.2.1 helyett.** A glifeket a jelenlegi FreeType raszterizálja, ezért a glifek képpontjai és metrikái eltérnek a régi programétól (jobb irányba). A TrueType betűtípusoknál a FreeType saját auto-hinterjét használja: a régi verzió 12 pt-nál elhagyhatta az „i” és „j” pontját olyan betűtípusokban, mint a Microgramma. Az új „Élsimítás” beállítással választható a képpontokhoz igazított „éles” (alapértelmezett, ajánlott) vagy a lágyabb „lágy” (light hinting) mód, amely hívebben követi a betű körvonalait.
- **Grafikus felület.** Három lap: betűtípus és beállítások, karaktertábla, előnézet. A felület 9 nyelvre fordított (magyar, orosz, angol, lengyel, cseh, francia, német, olasz, spanyol); alapértelmezésben az angol. A konzolos változat üzenetei angolul maradnak.
- **Beépített kódlapok.** Külső `unicodeMap` fájlra már nincs szükség: 17 kódolás van beépítve (Windows-1250/1251/1252/1253/1254/1257, ISO-8859-1/2/5/9/15/16, KOI8-R, KOI8-U, CP866, valamint két készlet a The Dark Modhoz: `tdm-latin` és `tdm-russian`). Az unicode.org „Format A” formátumú `unicodeMap` fájl továbbra is betölthető, és a táblázat közvetlenül a programban szerkeszthető.
- **Karaktertábla-szerkesztő.** Mind a 256 hely rácsban látható: fehér — a karakter megvan a betűtípusban, piros — hiányzik a betűtípusból, sárga — kézzel módosítva, szürke — nem használt. A kiválasztott cellához megadható a karakter vagy hexadecimális Unicode-kódja, a karakter eltávolítható vagy visszaállítható a kódlapból. A tábla `.map` fájlként (Format A) betölthető és menthető. Ha kézzel módosították, a betűtípus készítésekor automatikusan a betűtípus mellé mentődik.
- **Előnézet.** Az „Előnézet” lap a mintaszöveget a kiválasztott betűtípussal és méretben úgy rajzolja ki, ahogy a játékmotor elrendezi, vagy a legenerált textúralapokat mutatja. Változtatható a nagyítás (1×–4×), bekapcsolhatók a glifkeretek, váltható a háttér, és az egérrel egy textúrán lévő glifre mutatva láthatók a metrikái és a textúrakoordinátái. A mintaszöveg szerkeszthető. Az előnézet a motor elrendezését követi, de nem minden effektusát (például a ragyogást).
- **DDS-lehetőségek.** A DDS menthető DXT3-ban (alapértelmezett — a játék eredeti betűtípusainak formátuma), DXT5-ben (kissé simább betűszélek) vagy tömörítetlen RGBA-ban (veszteségmentes, négyszer akkora). A teljes mipmap-lánc kiíródik.
- **Mod-elrendezés.** Az eredmény menthető külön mappába a betűtípus nevével, vagy közvetlenül a mod szerkezetébe: `fonts/<nyelv>/<név>/` a DAT és TGA, `dds/fonts/<nyelv>/<név>/` a DDS számára.
- **Beállítások, fogd és vidd, parancssor.** A beállítások `.d3font` fájlba menthetők és onnan betölthetők; az utolsó munkamenet a következő indításkor visszaáll (`%APPDATA%\D3FontStudio\last.d3font`). Fájlok húzhatók az ablakra: betűtípusok (`.ttf`/`.otf`/`.ttc`), `.dat` a `placeAt`-hez, `.map`/`.txt` táblák és `.d3font` beállítások. Az ablak mutatja az aktuális beállításoknak megfelelő konzolparancsot, „Másolás” gombbal.
- **Javítások.** Az origótól balra kilógó jeleknél az eredeti a bal oldali eltolásukat a `xSkip`-hez is hozzáadta, ami kis méreteknél felesleges rést hagyott utánuk; ez javítva. A betűtípus neve továbbra is a DAT-ba illesztéshez levágódik, de a figyelmeztetés és a határok most helyesek (17 karakter a megadott névhez, 16 a betűtípusfájlból vett névhez).
- **Megőrzött kompatibilitás.** A DAT formátum (20548 bájt, 256 karakterhely), a textúranevek (`<név>_<oldal>_<méret>.tga/.dds`, `fontImage_<méret>.dat`), a csomagolási logika és a v1.2 összes parancssori paramétere a régiek szerint működik. Az eredményt a Doom 3-ban ellenőrizték.
- **Forráskód.** A kód sokkal kisebb az eredetinél: 11 fájl a `src\` mappában kb. 40 helyett, DevIL-könyvtárak és burkolók nélkül. Egy közös magot használ a konzolos és a grafikus változat is.

### A csomag tartalma

```
D3FontStudio.exe               grafikus változat
ExportUnicodeFontToDoom3.exe   konzolos változat (kompatibilis a v1.2-vel)
LICENSE                        a GNU GPL v3 licencszövege
source\
  build.sh                     fordítási szkript (MSYS2 / MinGW-w64)
  src\core\                    közös mag: FreeType-raszterizálás, TGA/DDS/DAT írása, kódlapok, fordítások
  src\cli\                     konzolos felület
  src\gui\                     Windows felület
  third_party\freetype-2.15.0\ FreeType 2.15.0 forrása (a LICENSE.TXT fájllal)
```

### Rendszerkövetelmények

Windows 7 vagy újabb, 32 és 64 bites. Mindkét program 32 bites, statikusan linkelt, és nem igényel további DLL-t vagy futtatókörnyezetet. A grafikus felület figyelembe veszi a DPI-skálázást.

### A D3 Font Studio használata

A felület angolul indul; a nyelv a „Nyelv / Language” menüben választható és megjegyződik. Első indításkor a kódlap a Windows felület nyelvét követi (oroszhoz Windows-1251, lengyelhez, csehhez és magyarhoz Windows-1250, egyébként Windows-1252), a kimeneti mappa a `Dokumentumok\D3Fonts`, a 12, 24 és 48 méret be van jelölve, és a TGA kimenet be van kapcsolva.

**„Betűtípus és beállítások” lap**

- **Fájl** — a forrás betűtípus: írjon be elérési utat, nyomja meg a „Tallózás…” gombot, vagy húzza az ablakra a fájlt. Alatta a betűtípuscsalád és az látható, hogy a választott kódlap hány karaktere hiányzik a betűtípusból.
- **Név a játékban** — a betűtípus neve a játékban és a textúranevek eleje: latin betűk, számjegyek és `_`, legfeljebb 17 karakter (16, ha a betűtípushoz 10 vagy több textúra kell). A Doom 3 eredeti betűtípusainál például `bank` (BankGothic), `micro` (Microgramma) és `an` (Arial). A mező melletti számláló a hosszt mutatja; a be nem férő karakterek `_`-ra cserélődnek.
- **Kódlap** — melyik 256 Unicode-karakter foglalja el a betűtípus 256 helyét. Az orosz Doom 3-hoz Windows-1251; a The Dark Modhoz a `tdm-russian` és `tdm-latin` készletek tartoznak a TDM-ben szokásos pozíciókkal.
- **Kimenet / Mappa** — hová kerüljön az eredmény. „Külön mappa a betűtípus nevével”: `<mappa>\<név>\`. „Modba”: `<mappa>\fonts\<nyelv>\<név>\`, DDS esetén `dds\fonts\<nyelv>\<név>\`, ahol a `<mappa>` a mod gyökere (a The Dark Modnál a küldetés mappája), a nyelv pedig az a mappa, amelyet a játék adott nyelvhez olvas (`english`, `russian`, `polish`, `czech`, `hungarian`, `french`, `german`, `italian`, `spanish`; más is beírható).
- **Textúrák** — TGA és/vagy DDS, valamint a DDS formátuma: DXT3 (mint a játékban), DXT5 vagy RGBA.
- **Méretek** — alapértelmezésben a 12, 24 és 48 bejelölve; továbbiak (4–200) szóközzel vagy vesszővel elválasztva adhatók hozzá.
- **glyphScale** — „48 / méret (ezt várja a játék)” (alapértelmezett a programban) vagy „legnagyobb / méret (mint az eredeti)”. A 48 pt kiválasztásakor a kettő ugyanaz.
- **Megjelenés és csomagolás** — „Vastagítás” (−128…256, 1/64 képpontban; >0 vastagabb, <0 vékonyabb); „Margó” (0–15 üres képpont minden textúra tetején és bal oldalán, pl. a Mason betűtípus ragyogásához); „Sűrű elrendezés (compact)” (sűrűbb elrendezés; 48 pt-nál körülbelül feleannyi textúra); „Nagy felbontás (hirez)” (512×512-es textúrák dupla méretű jelekkel; a képernyőn a méretek nem változnak); xOffsetFix (font — az egész betűtípus eltolása, alapértelmezett; glyph — csak az érintett jelek; none — nincs javítás); „Eltolás a régi módon” (kompatibilitáshoz); „Eltolási figyelmeztetés nélkül”; „Élsimítás” (éles / lágy).
- **Speciális** — „Első textúra sorszáma” (`-startFileNumber`, meglévő betűtípus kiegészítéséhez); `placeAt (DAT)` — kísérleti: a jelek helyét egy meglévő DAT-fájlból veszi (csak egy méret, általában hirez-zel). A „Név és méret a DAT-ból” gomb a kiválasztott DAT-fájlból veszi át a betűtípus nevét és pontméretét.

Az egyes vezérlők tippjei megmutatják az adott beállításnak megfelelő parancssori paramétert.

**„Karaktertábla” lap**

Válasszon kódlapot vagy töltsön be egy `.map` fájlt. A rács mind a 256 bájtos kódot mutatja. Kattintson egy cellára, és szerkessze a jobb oldalon: írjon be egy karaktert vagy annak hexadecimális Unicode-kódját, majd nyomja meg az „Alkalmaz” gombot, vagy távolítsa el a karaktert (Del) / állítsa vissza a kódlapból. A „Map mentése…” `.map` fájlt ír Format A formátumban. Ha a táblát kézzel szerkesztették, a betűtípus készítésekor `<kimeneti mappa>\<név>.map` néven mentődik, és az ablakban látható parancs erre a fájlra hivatkozik.

**„Előnézet” lap**

Nyomja meg az „Előnézet” gombot (vagy az alsó Előnézet gombot), hogy az aktuális beállításokkal előnézet készüljön. Válasszon méretet; a „Szöveg” a mintaszöveget a játékhoz hasonlóan rajzolja ki (a mintaszöveg a vászon feletti mezőben szerkeszthető), a „Textúrák” a legenerált lapokat mutatja. Választható 1×–4× nagyítás, bekapcsolhatók a keretek, váltható a háttér (sötét, világos, kockás), és az egérrel egy textúrán lévő glifre mutatva látható a bájtos kódja, Unicode-ja, mérete, `top`, `xSkip` és a textúra neve. A szövegben a piros keretek azokat a karaktereket jelölik, amelyek nincsenek a választott kódlapban.

**A betűtípus elkészítése és hozzáadása a játékhoz**

Nyomja meg a „Betűtípus készítése” gombot (jobb lent). Ha a célmappában már van ilyen betűtípus, a program felülírás előtt rákérdez. Export után felajánlja a kimeneti mappa megnyitását. A kézzel módosított karaktertábla `<név>.map` néven a betűtípus mellé mentődik.

- Modszerkezet: `<mod gyökere>\fonts\<nyelv>\<név>\fontImage_<méret>.dat` és a TGA-fájlok, a DDS-fájlok pedig a `<mod gyökere>\dds\fonts\<nyelv>\<név>\` mappában. A Doom 3-ban az alapmappa a `base\`, a The Dark Modban a küldetés mappája (vagy az abban lévő `.pk4`).
- A `.pk4` közönséges zip-archívum: csomagolja bele a `fonts` és `dds` mappákat.
- Meglévő betűtípus cseréjéhez írja be „Név a játékban” mezőbe a mappájának nevét (a Doom 3-ban: `an`, `bank`, `micro`), és a nyelv mappáját, amelyet a játék olvas.
- Ellenőrizze az eredményt a játékban: az előnézet a motor elrendezését követi, de nem minden effektusát.

### Konzolos változat

```
ExportUnicodeFontToDoom3.exe <betűtípusfájl> (-unicodeMap <fájl> | -codepage <id>) [beállítások]
```

A súgót a `-help`, `-?` vagy `-h` írja ki. A kapcsolók `-` vagy `/` jellel kezdődhetnek. Példák:

```
ExportUnicodeFontToDoom3.exe C:\fonts\Arial.ttf -codepage cp1251 -name an -textureFormat tga -textureFormat dds -out C:\game\base -modLayout russian
ExportUnicodeFontToDoom3.exe -listCodepages
```

| Paraméter | Leírás |
|---|---|
| `-size <pt>` | Pontméret (4–200), többször is megadható; alapértelmezett: 12, 24, 48. |
| `-name <name>` | A betűtípus neve a játékban és a textúranevek eleje (legfeljebb 17 karakter). |
| `-xOffsetFix <none\|glyph\|font>` | A kezdőpont elé balra kilógó jelek kezelése; alapértelmezett: `font`. |
| `-textureFormat <tga\|dds>` | Textúraformátum, többször is megadható; alapértelmezett: `tga`. |
| `-noXOffsetWarnings` | Ne írjon figyelmeztetést az X eltolásról. |
| `-unicodeMap <fájl>` | Karaktertábla unicode.org „Format A” formátumban. |
| `-startFileNumber <0..99>` | Az első textúra sorszáma. |
| `-awayFromEdge <0..15>` | Üres képpontok minden textúra tetején és bal oldalán. |
| `-compact` | Sűrű glifcsomagolás. |
| `-hirez`, `-hires` | 512×512-es textúrák dupla méretű glifekkel. |
| `-bolding <-128..256>` | A körvonalak vastagítása (>0) vagy vékonyítása (<0), 1/64 képpontban. |
| `-placeAt <DAT>`, `-inPlace <DAT>` | Kísérleti: a glifek helyének átvétele egy meglévő DAT-ból. |
| `-codepage <id>` | **Új.** Beépített kódlap a `-unicodeMap` helyett. |
| `-listCodepages` | **Új.** A beépített kódlapok listázása és kilépés. |
| `-out <mappa>` | **Új.** Alap kimeneti mappa; alapértelmezett: az aktuális. |
| `-modLayout <nyelv>` | **Új.** Írás a `fonts/<nyelv>/<név>/` és `dds/fonts/<nyelv>/<név>/` mappákba. |
| `-ddsFormat <dxt3\|dxt5\|rgba>` | **Új.** DDS-formátum; alapértelmezett: `dxt3`. |
| `-engineScale` | **Új.** `glyphScale = 48 / méret`; alapértelmezett: legnagyobb méret / méret. |
| `-legacyXOffset` | **Új.** A bal oldali eltolások mérése a 0–255 kódokon, mint a régi programnál. |
| `-lightHinting` | **Új.** Lágyabb betűformák. |

A konzolos változat a v1.2-höz hasonlóan alapértelmezésben az aktuális mappába ír, TGA-t készít, és az eredeti `glyphScale` szabályt használja.

### Fordítás forrásból

Szükséges: MSYS2 a MinGW-w64 eszközkészlettel (a szkript alapértelmezésben a 32 bites `i686-w64-mingw32-` előtagot használja; a natív MSYS2 `mingw32` vagy más előtag esetén állítsa be a `CROSS=` értékét). A FreeType 2.15.0 forrása már mellékelve van. A `source` mappában futtassa:

```
sh build.sh
```

A szkript lefordítja a statikus FreeType-könyvtárat és mindkét programot a `source\bin` mappába. DevIL vagy más külső könyvtár nem kell. A forrás hagyományos C++17 a Win32 API-val, így más fordítóval is fordítható (a szkript a referenciafordítás); Visual Studio-projektfájlok nincsenek mellékelve.

### Szerzők és licenc

- ExportFontToDoom3 © Grant Davies, 2005.
- ExportUnicodeFontToDoom3 v1.2 — Geep, The Dark Mod, 2025–2026; az ExportFontToDoom3All256 és Crispy, valamint más TDM-közreműködők munkája alapján. A The Dark Mod nyílt forrású licencével (GPLv3 vagy későbbi verzió) terjesztve.
- FreeType 2.15.0 © The FreeType Project (www.freetype.org); lásd `source\third_party\freetype-2.15.0\LICENSE.TXT`. Portions of this software are copyright © 2026 The FreeType Project (www.freetype.org). All rights reserved.
- A D3 Font Studio a GNU General Public License 3. vagy annál későbbi verziója (GPL-3.0-or-later) szerint kerül terjesztésre; a teljes szöveg a `LICENSE` fájlban található.

---

## Français

D3 Font Studio convertit les polices TrueType/OpenType (`.ttf`, `.otf`, `.ttc`) au format des polices bitmap de Doom 3 (2004) et de The Dark Mod : un descripteur `.dat` et des pages de textures `.tga`/`.dds`. C’est une version repensée de l’outil en ligne de commande **ExportUnicodeFontToDoom3 v1.2** de Geep (The Dark Mod), lui-même issu d’**ExportFontToDoom3** de Grant Davies (2005).

Le paquet contient deux programmes construits à partir du même cœur :

- **D3FontStudio.exe** — version graphique (Windows, version 1.2) ;
- **ExportUnicodeFontToDoom3.exe** — version console (bannière v2.0), compatible avec la v1.2 pour les options de ligne de commande et étendue de nouvelles options.

### Ce qui change par rapport à la v1.2 d’origine

- **Aucune DLL externe.** L’original exigeait `DevIL.dll`, `ILU.dll` et `ILUT.dll` (DevIL 1.6.7) à côté de l’exécutable. DevIL n’est plus utilisé : les fichiers TGA, DDS et DAT sont écrits par le programme lui-même. FreeType est lié statiquement et les exécutables sont eux aussi compilés statiquement : chaque programme est donc un seul fichier `.exe`, sans DLL ni bibliothèque d’exécution supplémentaire.
- **FreeType 2.15.0 au lieu de 2.2.1.** Les glyphes sont rasterisés par la version actuelle de FreeType ; les pixels et les métriques des glyphes diffèrent donc de l’ancien outil (en mieux). Pour les polices TrueType, c’est l’auto-hinter de FreeType qui est utilisé : l’ancienne version pouvait perdre les points des « i » et « j » à 12 pt dans des polices comme Microgramma. La nouvelle option « Lissage » permet de choisir des lettres « nettes » alignées sur les pixels (par défaut, conseillé) ou un lissage « doux » (light hinting), plus fidèle aux contours de la police.
- **Interface graphique.** Trois onglets : police et options, table des caractères, aperçu. L’interface est traduite en 9 langues (français, russe, anglais, polonais, tchèque, hongrois, allemand, italien, espagnol) ; l’anglais est sélectionné par défaut. Les messages de la version console restent en anglais.
- **Pages de codes intégrées.** Plus besoin de fichier `unicodeMap` externe : 17 encodages sont intégrés (Windows-1250/1251/1252/1253/1254/1257, ISO-8859-1/2/5/9/15/16, KOI8-R, KOI8-U, CP866 et deux jeux pour The Dark Mod : `tdm-latin` et `tdm-russian`). Un fichier `unicodeMap` au format « Format A » d’unicode.org peut toujours être chargé, et la table peut être modifiée directement dans le programme.
- **Éditeur de table des caractères.** Les 256 cases sont affichées en grille : blanc — le caractère est dans la police, rouge — absent de la police, jaune — modifié à la main, gris — inutilisé. Pour la case sélectionnée, on peut saisir un caractère ou son code Unicode hexadécimal, le retirer ou le restaurer depuis l’encodage. La table peut être chargée et enregistrée dans un fichier `.map` (Format A). Si elle a été modifiée à la main, elle est enregistrée automatiquement à côté de la police lors de sa création.
- **Aperçu.** L’onglet « Aperçu » affiche un texte d’exemple dans la police et la taille choisies, disposé comme le fait le moteur, ou les pages de textures générées. On peut changer le zoom (1× à 4×), afficher les cadres des glyphes, changer le fond, et survoler un glyphe sur une texture pour voir ses métriques et ses coordonnées. Le texte d’exemple est modifiable. L’aperçu suit la mise en page du moteur, mais pas tous ses effets (comme le halo).
- **Options DDS.** Les fichiers DDS peuvent être en DXT3 (par défaut, le format des polices d’origine du jeu), DXT5 (bords des lettres un peu plus doux) ou RGBA non compressé (sans perte, quatre fois plus gros). La chaîne complète des mipmaps est écrite.
- **Organisation pour un mod.** Le résultat peut être écrit dans un dossier séparé portant le nom de la police, ou directement dans l’arborescence du mod : `fonts/<langue>/<nom>/` pour le DAT et les TGA, `dds/fonts/<langue>/<nom>/` pour les DDS.
- **Réglages, glisser-déposer, ligne de commande.** Les réglages peuvent être enregistrés dans un fichier `.d3font` et rechargés ; la dernière session est restaurée au lancement suivant (`%APPDATA%\D3FontStudio\last.d3font`). On peut déposer des fichiers sur la fenêtre : polices (`.ttf`/`.otf`/`.ttc`), `.dat` pour `placeAt`, tables `.map`/`.txt` et réglages `.d3font`. La fenêtre affiche la commande console équivalente aux réglages actuels, avec un bouton « Copier ».
- **Corrections.** Pour les glyphes dépassant à gauche de l’origine, l’original ajoutait aussi leur décalage gauche à `xSkip`, ce qui laissait un espace supplémentaire après eux aux petites tailles ; c’est corrigé. Le nom de la police est toujours tronqué pour tenir dans le DAT, mais l’avertissement et les limites sont désormais exacts (17 caractères pour un nom donné, 16 pour un nom repris du fichier de police).
- **Compatibilité conservée.** Le format DAT (20548 octets, 256 emplacements), les noms de textures (`<nom>_<page>_<taille>.tga/.dds`, `fontImage_<taille>.dat`), la logique de placement et toutes les options de ligne de commande de la v1.2 fonctionnent comme avant. Le résultat a été vérifié dans Doom 3.
- **Code source.** Le code est bien plus compact que l’original : 11 fichiers dans `src\` au lieu d’une quarantaine, sans bibliothèques ni enveloppes DevIL. Un même cœur sert à la version console et à la version graphique.

### Contenu du paquet

```
D3FontStudio.exe               version graphique
ExportUnicodeFontToDoom3.exe   version console (compatible avec la v1.2)
LICENSE                        texte de la licence GNU GPL v3
source\
  build.sh                     script de compilation (MSYS2 / MinGW-w64)
  src\core\                    cœur commun : rasterisation FreeType, écriture TGA/DDS/DAT, pages de codes, traductions
  src\cli\                     interface console
  src\gui\                     interface Windows
  third_party\freetype-2.15.0\ sources de FreeType 2.15.0 (avec son LICENSE.TXT)
```

### Configuration requise

Windows 7 ou plus récent, 32 ou 64 bits. Les deux exécutables sont en 32 bits, liés statiquement et ne demandent ni DLL ni bibliothèque d’exécution. L’interface graphique tient compte de la mise à l’échelle DPI.

### Utiliser D3 Font Studio

L’interface démarre en anglais ; la langue se choisit dans le menu « Langue / Language » et est mémorisée. Au premier lancement, la page de codes suit la langue d’affichage de Windows (Windows-1251 pour le russe, Windows-1250 pour le polonais, le tchèque et le hongrois, Windows-1252 sinon), le dossier de sortie est `Documents\D3Fonts`, les tailles 12, 24 et 48 sont cochées et la sortie TGA est activée.

**Onglet « Police et options »**

- **Fichier** — la police source : saisissez un chemin, cliquez sur « Parcourir… » ou déposez un fichier sur la fenêtre. En dessous figurent la famille de la police et le nombre de caractères manquants de la page de codes choisie.
- **Nom en jeu** — le nom de la police dans le jeu et le préfixe des noms de textures : lettres latines, chiffres et `_`, jusqu’à 17 caractères (16 si la police demande 10 textures ou plus). Pour les polices d’origine de Doom 3, ce sont par exemple `bank` (BankGothic), `micro` (Microgramma) et `an` (Arial). Le compteur à côté du champ indique la longueur ; les caractères en trop sont remplacés par `_`.
- **Encodage** — quels 256 caractères Unicode occupent les 256 emplacements de la police. Pour Doom 3 en russe, on utilise Windows-1251 ; pour The Dark Mod, les jeux `tdm-russian` et `tdm-latin` reprennent les positions propres à TDM.
- **Sortie / Dossier** — où écrire le résultat. « Un dossier au nom de la police » : `<dossier>\<nom>\`. « Mod » : `<dossier>\fonts\<langue>\<nom>\` et pour les DDS `dds\fonts\<langue>\<nom>\`, où `<dossier>` est la racine du mod (pour The Dark Mod, le dossier de votre mission) et la langue le dossier que le jeu lit pour cette langue (`english`, `russian`, `polish`, `czech`, `hungarian`, `french`, `german`, `italian`, `spanish` ; une autre valeur peut aussi être saisie).
- **Textures** — TGA et/ou DDS, et le format DDS : DXT3 (comme dans le jeu), DXT5 ou RGBA.
- **Tailles** — 12, 24 et 48 sont cochées par défaut ; d’autres tailles (4–200) peuvent être ajoutées, séparées par des espaces ou des virgules.
- **glyphScale** — « 48 / taille (attendu par le jeu) » (par défaut dans le programme) ou « plus grande / taille (outil d’origine) ». Les deux sont identiques si 48 pt est coché.
- **Apparence et placement** — « Graisse » (−128…256 en 1/64 de pixel ; >0 plus épais, <0 plus fin) ; « Marge du bord » (0–15 pixels vides en haut et à gauche de chaque texture, p. ex. pour le halo de la police Mason) ; « Placement serré (compact) » (glyphes plus rapprochés ; environ deux fois moins de textures en 48 pt) ; « Haute résolution (hirez) » (textures 512×512 avec des glyphes deux fois plus grands ; les dimensions à l’écran ne changent pas) ; xOffsetFix (font — décaler toute la police, par défaut ; glyph — seulement les glyphes concernés ; none — aucune correction) ; « Décalage à l’ancienne » (pour la compatibilité) ; « Sans avertissement de décalage » ; « Lissage » (net / doux).
- **Avancé** — « Numéro de la 1re texture » (`-startFileNumber`, pour compléter une police existante) ; `placeAt (DAT)` — expérimental : reprendre les positions des glyphes d’un fichier DAT existant (une seule taille, en général avec hirez). Le bouton « Nom et taille depuis le DAT » reprend le nom de la police et la taille en points depuis le fichier DAT choisi.

Les infobulles des contrôles indiquent l’équivalent de chaque option en ligne de commande.

**Onglet « Table des caractères »**

Choisissez un encodage ou chargez un fichier `.map`. La grille montre les 256 codes d’octet. Cliquez sur une case pour la modifier à droite : saisissez un caractère ou son code Unicode hexadécimal puis cliquez sur « Appliquer », ou retirez le caractère (Suppr) / restaurez-le depuis l’encodage. « Enregistrer le map… » écrit un fichier `.map` au format Format A. Si la table a été modifiée à la main, elle est enregistrée sous `<dossier de sortie>\<nom>.map` lors de la création de la police, et la ligne de commande affichée dans la fenêtre renvoie à ce fichier.

**Onglet « Aperçu »**

Cliquez sur « Aperçu » (ou le bouton Aperçu en bas) pour construire un aperçu avec les réglages actuels. Choisissez la taille ; « Texte » montre le texte d’exemple rendu comme dans le jeu (le texte se modifie dans le champ au-dessus de la zone d’affichage), « Textures » montre les pages générées. Vous pouvez choisir le zoom 1×–4×, afficher les cadres, changer le fond (sombre, clair, damier) et survoler un glyphe sur une texture pour voir son code d’octet, son Unicode, sa taille, `top`, `xSkip` et le nom de la texture. Les cadres rouges dans le texte signalent les caractères absents de l’encodage choisi.

**Créer la police et l’ajouter au jeu**

Cliquez sur « Créer la police » (en bas à droite). Si le dossier cible contient déjà cette police, le programme demande confirmation avant de l’écraser. Après l’export, il propose d’ouvrir le dossier de sortie. Une table des caractères modifiée à la main est enregistrée à côté de la police sous `<nom>.map`.

- Arborescence du mod : `<racine du mod>\fonts\<langue>\<nom>\fontImage_<taille>.dat` et les fichiers TGA, les DDS dans `<racine du mod>\dds\fonts\<langue>\<nom>\`. Dans Doom 3, le dossier de base est `base\` ; dans The Dark Mod, c’est le dossier de la mission (ou un `.pk4` dans celui-ci).
- Un `.pk4` est une simple archive zip : placez-y les dossiers `fonts` et `dds`.
- Pour remplacer une police d’origine, mettez le nom de son dossier comme nom en jeu (dans Doom 3 : `an`, `bank`, `micro`) et le dossier de langue que lit le jeu.
- Vérifiez le résultat en jeu : l’aperçu suit la mise en page du moteur, mais pas tous ses effets.

### Version console

```
ExportUnicodeFontToDoom3.exe <fichier de police> (-unicodeMap <fichier> | -codepage <id>) [options]
```

`-help`, `-?` ou `-h` affichent l’aide. Les commutateurs peuvent commencer par `-` ou `/`. Exemples :

```
ExportUnicodeFontToDoom3.exe C:\fonts\Arial.ttf -codepage cp1251 -name an -textureFormat tga -textureFormat dds -out C:\game\base -modLayout russian
ExportUnicodeFontToDoom3.exe -listCodepages
```

| Option | Description |
|---|---|
| `-size <pt>` | Taille en points (4–200), répétable ; par défaut 12, 24, 48. |
| `-name <name>` | Nom de la police en jeu et préfixe des textures (17 caractères au plus). |
| `-xOffsetFix <none\|glyph\|font>` | Traitement des glyphes dépassant à gauche de l’origine ; par défaut `font`. |
| `-textureFormat <tga\|dds>` | Format de texture, répétable ; par défaut `tga`. |
| `-noXOffsetWarnings` | Masquer les avertissements de décalage en X. |
| `-unicodeMap <fichier>` | Table de caractères au format « Format A » d’unicode.org. |
| `-startFileNumber <0..99>` | Numéro de la première texture. |
| `-awayFromEdge <0..15>` | Pixels vides en haut et à gauche de chaque texture. |
| `-compact` | Placement serré des glyphes. |
| `-hirez`, `-hires` | Textures 512×512 avec glyphes deux fois plus grands. |
| `-bolding <-128..256>` | Épaissit (>0) ou amincit (<0) les contours, en 1/64 de pixel. |
| `-placeAt <DAT>`, `-inPlace <DAT>` | Expérimental : reprendre les positions des glyphes d’un DAT existant. |
| `-codepage <id>` | **Nouveau.** Page de codes intégrée au lieu de `-unicodeMap`. |
| `-listCodepages` | **Nouveau.** Afficher les pages de codes intégrées et quitter. |
| `-out <dossier>` | **Nouveau.** Dossier de sortie de base ; par défaut le dossier courant. |
| `-modLayout <langue>` | **Nouveau.** Écrire dans `fonts/<langue>/<nom>/` et `dds/fonts/<langue>/<nom>/`. |
| `-ddsFormat <dxt3\|dxt5\|rgba>` | **Nouveau.** Format DDS ; par défaut `dxt3`. |
| `-engineScale` | **Nouveau.** `glyphScale = 48 / taille` ; par défaut plus grande taille / taille. |
| `-legacyXOffset` | **Nouveau.** Mesurer les décalages gauches sur les codes 0–255 comme l’ancien outil. |
| `-lightHinting` | **Nouveau.** Formes des lettres plus douces. |

Comme la v1.2, la version console écrit par défaut dans le dossier courant, produit des TGA et applique la règle d’origine pour `glyphScale`.

### Compiler depuis les sources

Il faut MSYS2 avec la chaîne d’outils MinGW-w64 (le script utilise par défaut le préfixe 32 bits `i686-w64-mingw32-` ; pour le `mingw32` natif de MSYS2 ou un autre préfixe, définissez `CROSS=`). Les sources de FreeType 2.15.0 sont déjà fournies. Dans le dossier `source`, lancez :

```
sh build.sh
```

Le script compile une bibliothèque FreeType statique et les deux programmes dans `source\bin`. Aucune bibliothèque DevIL ou tierce n’est nécessaire. Le code est du C++17 ordinaire avec l’API Win32 ; il peut donc être compilé avec un autre compilateur (le script est la compilation de référence) ; les fichiers de projet Visual Studio ne sont pas fournis.

### Crédits et licence

- ExportFontToDoom3 © Grant Davies, 2005.
- ExportUnicodeFontToDoom3 v1.2 — Geep, The Dark Mod, 2025–2026 ; d’après ExportFontToDoom3All256 et le travail de Crispy et d’autres contributeurs de TDM. Distribué sous la licence open source de The Dark Mod (GPLv3 ou ultérieure).
- FreeType 2.15.0 © The FreeType Project (www.freetype.org) ; voir `source\third_party\freetype-2.15.0\LICENSE.TXT`. Portions of this software are copyright © 2026 The FreeType Project (www.freetype.org). All rights reserved.
- D3 Font Studio est distribué sous la licence GNU General Public License, version 3 ou ultérieure (GPL-3.0-or-later) ; le texte intégral se trouve dans le fichier `LICENSE`.

---

## Deutsch

D3 Font Studio wandelt TrueType-/OpenType-Schriften (`.ttf`, `.otf`, `.ttc`) in das Bitmap-Schriftformat von Doom 3 (2004) und The Dark Mod um: eine `.dat`-Beschreibungsdatei und `.tga`/`.dds`-Texturseiten. Es ist eine neu entworfene Version des Konsolenwerkzeugs **ExportUnicodeFontToDoom3 v1.2** von Geep (The Dark Mod), das wiederum auf **ExportFontToDoom3** von Grant Davies (2005) zurückgeht.

Das Paket enthält zwei Programme, die aus demselben Kern gebaut werden:

- **D3FontStudio.exe** — grafische Version (Windows, Version 1.2);
- **ExportUnicodeFontToDoom3.exe** — Konsolenversion (Banner v2.0), bei den Kommandozeilenoptionen kompatibel mit v1.2 und um neue Optionen erweitert.

### Unterschiede zur Originalversion v1.2

- **Keine externen DLLs.** Das Original brauchte `DevIL.dll`, `ILU.dll` und `ILUT.dll` (DevIL 1.6.7) neben der EXE. DevIL wird nicht mehr verwendet: TGA-, DDS- und DAT-Dateien schreibt das Programm selbst. FreeType wird statisch eingebunden und auch die Programme selbst werden statisch gebaut; jedes Programm ist daher eine einzelne `.exe`-Datei ohne zusätzliche DLLs oder Laufzeitbibliotheken.
- **FreeType 2.15.0 statt 2.2.1.** Glyphen werden mit dem aktuellen FreeType rasterisiert, daher unterscheiden sich Pixel und Metriken der Glyphen vom alten Werkzeug (zum Besseren). Bei TrueType-Schriften wird der eigene Auto-Hinter von FreeType verwendet: Die alte Version konnte bei 12 pt in Schriften wie Microgramma die Punkte auf „i“ und „j“ verlieren. Die neue Option „Glättung“ wählt zwischen „scharfen“, an Pixel ausgerichteten Buchstaben (Standard, empfohlen) und weicherem „Light-Hinting“, das den Umrissen der Schrift genauer folgt.
- **Grafische Oberfläche.** Drei Registerkarten: Schrift und Optionen, Zeichentabelle, Vorschau. Die Oberfläche ist in 9 Sprachen verfügbar (Deutsch, Russisch, Englisch, Polnisch, Tschechisch, Ungarisch, Französisch, Italienisch, Spanisch); standardmäßig ist Englisch gewählt. Die Meldungen der Konsolenversion bleiben englisch.
- **Eingebaute Codepages.** Eine externe `unicodeMap`-Datei ist nicht mehr nötig: 17 Kodierungen sind eingebaut (Windows-1250/1251/1252/1253/1254/1257, ISO-8859-1/2/5/9/15/16, KOI8-R, KOI8-U, CP866 sowie zwei Sätze für The Dark Mod: `tdm-latin` und `tdm-russian`). Eine `unicodeMap`-Datei im unicode.org-Format „Format A“ kann weiterhin geladen werden, und die Tabelle lässt sich direkt im Programm bearbeiten.
- **Editor der Zeichentabelle.** Alle 256 Plätze werden als Raster angezeigt: weiß — Zeichen ist in der Schrift, rot — fehlt in der Schrift, gelb — von Hand geändert, grau — unbenutzt. Für das gewählte Feld kann man ein Zeichen oder seinen hexadezimalen Unicode-Code eingeben, das Zeichen entfernen oder aus der Codepage wiederherstellen. Die Tabelle kann als `.map`-Datei (Format A) geladen und gespeichert werden. Wurde sie von Hand geändert, wird sie beim Erstellen der Schrift automatisch neben der Schrift gespeichert.
- **Vorschau.** Die Registerkarte „Vorschau“ zeichnet Beispieltext in der gewählten Schrift und Größe so, wie die Engine ihn setzt, oder zeigt die erzeugten Texturseiten. Man kann zoomen (1×–4×), Glyphenrahmen einblenden, den Hintergrund wechseln und mit der Maus über eine Glyphe auf einer Textur fahren, um ihre Metriken und Texturkoordinaten zu sehen. Der Beispieltext ist editierbar. Die Vorschau folgt dem Layout der Engine, aber nicht allen ihren Effekten (etwa dem Leuchten).
- **DDS-Optionen.** DDS-Dateien können als DXT3 (Standard, das Format der Originalschriften des Spiels), DXT5 (etwas weichere Buchstabenkanten) oder unkomprimiertes RGBA (verlustfrei, viermal so groß) geschrieben werden. Die vollständige Mipmap-Kette wird geschrieben.
- **Mod-Layout.** Das Ergebnis kann in einen eigenen Ordner mit dem Schriftnamen oder direkt in die Mod-Struktur geschrieben werden: `fonts/<Sprache>/<Name>/` für DAT und TGA, `dds/fonts/<Sprache>/<Name>/` für DDS.
- **Einstellungen, Drag & Drop, Kommandozeile.** Einstellungen lassen sich in eine `.d3font`-Datei speichern und daraus laden; die letzte Sitzung wird beim nächsten Start wiederhergestellt (`%APPDATA%\D3FontStudio\last.d3font`). Dateien können ins Fenster gezogen werden: Schriften (`.ttf`/`.otf`/`.ttc`), `.dat` für `placeAt`, `.map`/`.txt`-Tabellen und `.d3font`-Einstellungen. Das Fenster zeigt den passenden Konsolenbefehl zu den aktuellen Einstellungen, mit einer Schaltfläche „Kopieren“.
- **Korrekturen.** Bei Glyphen, die links über den Ursprung hinausragen, addierte das Original ihren linken Versatz auch zu `xSkip`, was bei kleinen Größen eine zusätzliche Lücke dahinter hinterließ; das ist behoben. Der Schriftname wird weiterhin für die DAT gekürzt, aber Warnung und Grenzen sind jetzt korrekt (17 Zeichen für einen vorgegebenen Namen, 16 für einen aus der Schriftdatei übernommenen Namen).
- **Kompatibilität erhalten.** DAT-Format (20548 Bytes, 256 Zeichenplätze), Texturnamen (`<Name>_<Seite>_<Größe>.tga/.dds`, `fontImage_<Größe>.dat`), Packlogik und alle Kommandozeilenoptionen von v1.2 funktionieren wie zuvor. Das Ergebnis wurde in Doom 3 geprüft.
- **Quellcode.** Der Code ist viel kleiner als das Original: 11 Dateien in `src\` statt etwa 40, ohne DevIL-Bibliotheken und Wrapper. Ein gemeinsamer Kern wird von Konsolen- und grafischer Version genutzt.

### Paketinhalt

```
D3FontStudio.exe               grafische Version
ExportUnicodeFontToDoom3.exe   Konsolenversion (kompatibel mit v1.2)
LICENSE                        Lizenztext der GNU GPL v3
source\
  build.sh                     Build-Skript (MSYS2 / MinGW-w64)
  src\core\                    gemeinsamer Kern: FreeType-Rasterung, TGA/DDS/DAT-Ausgabe, Codepages, Übersetzungen
  src\cli\                     Konsolen-Frontend
  src\gui\                     Windows-Oberfläche
  third_party\freetype-2.15.0\ FreeType-2.15.0-Quellen (mit LICENSE.TXT)
```

### Voraussetzungen

Windows 7 oder neuer, 32- oder 64-Bit. Beide Programme sind 32-Bit, statisch gelinkt und benötigen weder zusätzliche DLLs noch Laufzeitbibliotheken. Die Oberfläche berücksichtigt die DPI-Skalierung.

### D3 Font Studio verwenden

Die Oberfläche startet auf Englisch; die Sprache wird im Menü „Sprache / Language“ gewählt und gespeichert. Beim ersten Start folgt die Codepage der Anzeigesprache von Windows (Windows-1251 für Russisch, Windows-1250 für Polnisch, Tschechisch und Ungarisch, sonst Windows-1252), der Ausgabeordner ist `Dokumente\D3Fonts`, die Größen 12, 24 und 48 sind ausgewählt und die TGA-Ausgabe ist eingeschaltet.

**Registerkarte „Schrift und Optionen“**

- **Datei** — die Quellschrift: Pfad eingeben, „Auswählen…“ drücken oder die Datei ins Fenster ziehen. Darunter stehen die Schriftfamilie und wie viele Zeichen der gewählten Codepage in der Schrift fehlen.
- **Name im Spiel** — der Schriftname im Spiel und der Anfang der Texturnamen: lateinische Buchstaben, Ziffern und `_`, höchstens 17 Zeichen (16, wenn die Schrift 10 oder mehr Texturen braucht). Für die Originalschriften von Doom 3 sind das z. B. `bank` (BankGothic), `micro` (Microgramma) und `an` (Arial). Der Zähler neben dem Feld zeigt die Länge; nicht passende Zeichen werden durch `_` ersetzt.
- **Zeichensatz** — welche 256 Unicode-Zeichen die 256 Plätze der Schrift füllen. Für russisches Doom 3 wird Windows-1251 verwendet; für The Dark Mod gibt es die Sätze `tdm-russian` und `tdm-latin` mit den TDM-spezifischen Positionen.
- **Ausgabe / Ordner** — wohin das Ergebnis geschrieben wird. „Eigener Ordner mit dem Schriftnamen“: `<Ordner>\<Name>\`. „In Mod“: `<Ordner>\fonts\<Sprache>\<Name>\` und für DDS `dds\fonts\<Sprache>\<Name>\`, wobei `<Ordner>` der Mod-Stammordner ist (bei The Dark Mod der Ordner Ihrer Mission) und die Sprache der Ordner, den das Spiel für diese Sprache liest (`english`, `russian`, `polish`, `czech`, `hungarian`, `french`, `german`, `italian`, `spanish`; ein anderer kann ebenfalls eingegeben werden).
- **Texturen** — TGA und/oder DDS sowie das DDS-Format: DXT3 (wie im Spiel), DXT5 oder RGBA.
- **Größen** — 12, 24 und 48 sind standardmäßig ausgewählt; weitere (4–200) können durch Leerzeichen oder Kommas getrennt hinzugefügt werden.
- **glyphScale** — „48 / Größe (vom Spiel erwartet)“ (Standard im Programm) oder „größte / Größe (wie das Original)“. Bei gewählten 48 pt sind beide gleich.
- **Aussehen und Packen** — „Fettung“ (−128…256 in 1/64 Pixel; >0 dicker, <0 dünner); „Randabstand“ (0–15 leere Pixel oben und links in jeder Textur, z. B. für das Leuchten der Mason-Schrift); „Dicht packen (compact)“ (engere Anordnung; bei 48 pt etwa halb so viele Texturen); „Hohe Auflösung (hirez)“ (512×512-Texturen mit doppelt so großen Zeichen; die Maße am Bildschirm bleiben gleich); xOffsetFix (font — ganze Schrift verschieben, Standard; glyph — nur betroffene Zeichen; none — keine Korrektur); „Versatz wie im Original“ (für Kompatibilität); „Keine Versatz-Warnungen“; „Glättung“ (scharf / weich).
- **Erweitert** — „Erste Texturnummer“ (`-startFileNumber`, zum Ergänzen einer vorhandenen Schrift); `placeAt (DAT)` — experimentell: Zeichenpositionen aus einer vorhandenen DAT-Datei übernehmen (nur eine Größe, meist mit hirez). Die Schaltfläche „Name und Größe aus DAT“ übernimmt Schriftnamen und Punktgröße aus der gewählten DAT-Datei.

Die Tooltips der Bedienelemente nennen die entsprechende Kommandozeilenoption.

**Registerkarte „Zeichentabelle“**

Codepage wählen oder eine `.map`-Datei laden. Das Raster zeigt alle 256 Byte-Codes. Klicken Sie auf ein Feld, um es rechts zu bearbeiten: Zeichen oder seinen hexadezimalen Unicode-Code eingeben und „Übernehmen“ drücken, oder das Zeichen entfernen (Entf) / aus der Codepage wiederherstellen. „Map speichern…“ schreibt eine `.map`-Datei im Format A. Wurde die Tabelle von Hand bearbeitet, wird sie beim Erstellen der Schrift als `<Ausgabeordner>\<Name>.map` gespeichert, und der im Fenster gezeigte Befehl verweist auf diese Datei.

**Registerkarte „Vorschau“**

Drücken Sie „Vorschau“ (oder die Schaltfläche Vorschau unten), um eine Vorschau mit den aktuellen Einstellungen zu erstellen. Wählen Sie eine Größe; „Text“ zeigt den Beispieltext so, wie das Spiel ihn zeichnet (der Beispieltext ist im Feld über der Zeichenfläche editierbar), „Texturen“ zeigt die erzeugten Seiten. Man kann Zoom 1×–4× wählen, Rahmen einblenden, den Hintergrund wechseln (dunkel, hell, kariert) und mit der Maus über eine Glyphe auf einer Textur fahren, um Byte-Code, Unicode, Größe, `top`, `xSkip` und Texturnamen zu sehen. Rote Rahmen im Text kennzeichnen Zeichen, die in der gewählten Codepage fehlen.

**Schrift erstellen und ins Spiel einbauen**

Drücken Sie „Schrift erstellen“ (unten rechts). Enthält der Zielordner die Schrift bereits, fragt das Programm vor dem Überschreiben. Nach dem Export bietet es an, den Ausgabeordner zu öffnen. Eine von Hand geänderte Zeichentabelle wird als `<Name>.map` neben der Schrift gespeichert.

- Mod-Struktur: `<Mod-Stamm>\fonts\<Sprache>\<Name>\fontImage_<Größe>.dat` und die TGA-Dateien, DDS-Dateien in `<Mod-Stamm>\dds\fonts\<Sprache>\<Name>\`. In Doom 3 ist der Basisordner `base\`, in The Dark Mod der Missionsordner (oder eine `.pk4` darin).
- Eine `.pk4` ist ein normales Zip-Archiv: Packen Sie die Ordner `fonts` und `dds` hinein.
- Um eine Originalschrift zu ersetzen, tragen Sie als Namen im Spiel den Namen ihres Ordners ein (in Doom 3: `an`, `bank`, `micro`) und den Sprachordner, den das Spiel liest.
- Prüfen Sie das Ergebnis im Spiel: Die Vorschau folgt dem Layout der Engine, aber nicht allen Effekten.

### Konsolenversion

```
ExportUnicodeFontToDoom3.exe <Schriftdatei> (-unicodeMap <Datei> | -codepage <id>) [Optionen]
```

`-help`, `-?` oder `-h` geben die Hilfe aus. Schalter können mit `-` oder `/` beginnen. Beispiele:

```
ExportUnicodeFontToDoom3.exe C:\fonts\Arial.ttf -codepage cp1251 -name an -textureFormat tga -textureFormat dds -out C:\game\base -modLayout russian
ExportUnicodeFontToDoom3.exe -listCodepages
```

| Option | Beschreibung |
|---|---|
| `-size <pt>` | Punktgröße (4–200), wiederholbar; Standard 12, 24, 48. |
| `-name <name>` | Schriftname im Spiel und Texturpräfix (höchstens 17 Zeichen). |
| `-xOffsetFix <none\|glyph\|font>` | Umgang mit Zeichen, die links über den Ursprung hinausragen; Standard `font`. |
| `-textureFormat <tga\|dds>` | Texturformat, wiederholbar; Standard `tga`. |
| `-noXOffsetWarnings` | Keine Warnungen zum X-Versatz ausgeben. |
| `-unicodeMap <Datei>` | Zeichentabelle im unicode.org-Format „Format A“. |
| `-startFileNumber <0..99>` | Nummer der ersten Textur. |
| `-awayFromEdge <0..15>` | Leere Pixel oben und links in jeder Textur. |
| `-compact` | Dichtes Packen der Glyphen. |
| `-hirez`, `-hires` | 512×512-Texturen mit doppelt so großen Glyphen. |
| `-bolding <-128..256>` | Konturen verstärken (>0) oder verdünnen (<0), in 1/64 Pixel. |
| `-placeAt <DAT>`, `-inPlace <DAT>` | Experimentell: Glyphenpositionen aus einer vorhandenen DAT übernehmen. |
| `-codepage <id>` | **Neu.** Eingebaute Codepage statt `-unicodeMap`. |
| `-listCodepages` | **Neu.** Eingebaute Codepages auflisten und beenden. |
| `-out <Ordner>` | **Neu.** Basis-Ausgabeordner; Standard ist der aktuelle Ordner. |
| `-modLayout <Sprache>` | **Neu.** Schreiben in `fonts/<Sprache>/<Name>/` und `dds/fonts/<Sprache>/<Name>/`. |
| `-ddsFormat <dxt3\|dxt5\|rgba>` | **Neu.** DDS-Format; Standard `dxt3`. |
| `-engineScale` | **Neu.** `glyphScale = 48 / Größe`; Standard ist größte Größe / Größe. |
| `-legacyXOffset` | **Neu.** Linke Versätze auf Codes 0–255 messen wie das alte Werkzeug. |
| `-lightHinting` | **Neu.** Weichere Buchstabenformen. |

Wie v1.2 schreibt die Konsolenversion standardmäßig in den aktuellen Ordner, erzeugt TGA und behält die ursprüngliche `glyphScale`-Regel bei.

### Aus dem Quellcode bauen

Voraussetzung: MSYS2 mit der MinGW-w64-Toolchain (das Skript verwendet standardmäßig das 32-Bit-Präfix `i686-w64-mingw32-`; für das native MSYS2-`mingw32` oder ein anderes Präfix `CROSS=` setzen). Die FreeType-2.15.0-Quellen sind bereits enthalten. Im Ordner `source` ausführen:

```
sh build.sh
```

Das Skript kompiliert eine statische FreeType-Bibliothek und beide Programme nach `source\bin`. DevIL oder andere Drittbibliotheken werden nicht gebraucht. Der Quellcode ist reines C++17 mit Win32-API und lässt sich daher auch mit einem anderen Compiler bauen (das Skript ist der Referenz-Build); Visual-Studio-Projektdateien sind nicht enthalten.

### Autoren und Lizenz

- ExportFontToDoom3 © Grant Davies, 2005.
- ExportUnicodeFontToDoom3 v1.2 — Geep, The Dark Mod, 2025–2026; auf Basis von ExportFontToDoom3All256 und der Arbeit von Crispy und anderen TDM-Mitwirkenden. Unter der Open-Source-Lizenz von The Dark Mod (GPLv3 oder später) veröffentlicht.
- FreeType 2.15.0 © The FreeType Project (www.freetype.org); siehe `source\third_party\freetype-2.15.0\LICENSE.TXT`. Portions of this software are copyright © 2026 The FreeType Project (www.freetype.org). All rights reserved.
- D3 Font Studio steht unter der GNU General Public License, Version 3 oder später (GPL-3.0-or-later); der vollständige Text befindet sich in `LICENSE`.

---

## Italiano

D3 Font Studio converte font TrueType/OpenType (`.ttf`, `.otf`, `.ttc`) nel formato dei font bitmap di Doom 3 (2004) e The Dark Mod: un descrittore `.dat` e pagine di texture `.tga`/`.dds`. È una versione riprogettata dello strumento da console **ExportUnicodeFontToDoom3 v1.2** di Geep (The Dark Mod), a sua volta basato su **ExportFontToDoom3** di Grant Davies (2005).

Il pacchetto contiene due programmi compilati dallo stesso nucleo:

- **D3FontStudio.exe** — versione grafica (Windows, versione 1.2);
- **ExportUnicodeFontToDoom3.exe** — versione console (intestazione v2.0), compatibile con la v1.2 per le opzioni della riga di comando e ampliata con nuove opzioni.

### Cosa cambia rispetto alla v1.2 originale

- **Nessuna DLL esterna.** L’originale richiedeva `DevIL.dll`, `ILU.dll` e `ILUT.dll` (DevIL 1.6.7) accanto all’eseguibile. DevIL non viene più usato: i file TGA, DDS e DAT sono scritti dal programma stesso. FreeType è collegato staticamente e anche gli eseguibili sono compilati staticamente, quindi ogni programma è un unico file `.exe` che non richiede DLL aggiuntive né runtime.
- **FreeType 2.15.0 al posto di 2.2.1.** I glifi sono rasterizzati dalla versione attuale di FreeType, quindi pixel e metriche dei glifi differiscono dal vecchio strumento (in meglio). Per i font TrueType viene usato l’auto-hinter di FreeType: la vecchia versione poteva perdere i puntini su „i“ e „j“ a 12 pt in font come Microgramma. La nuova opzione «Contorni» permette di scegliere contorni «nitidi» allineati ai pixel (predefinito, consigliato) o «morbidi» (light hinting), più fedeli ai contorni del font.
- **Interfaccia grafica.** Tre schede: font e opzioni, tabella caratteri, anteprima. L’interfaccia è tradotta in 9 lingue (italiano, russo, inglese, polacco, ceco, ungherese, francese, tedesco, spagnolo); all’avvio è selezionato l’inglese. I messaggi della versione console restano in inglese.
- **Codepage integrate.** Non serve più un file `unicodeMap` esterno: sono integrate 17 codifiche (Windows-1250/1251/1252/1253/1254/1257, ISO-8859-1/2/5/9/15/16, KOI8-R, KOI8-U, CP866 e due set per The Dark Mod: `tdm-latin` e `tdm-russian`). Un file `unicodeMap` in formato «Format A» di unicode.org può ancora essere caricato e la tabella può essere modificata direttamente nel programma.
- **Editor della tabella caratteri.** Tutte le 256 celle sono mostrate in una griglia: bianche — il carattere è nel font, rosse — manca nel font, gialle — modificato a mano, grigie — non usato. Per la cella selezionata si può inserire un carattere o il suo codice Unicode esadecimale, rimuoverlo o ripristinarlo dalla codifica. La tabella può essere caricata e salvata in un file `.map` (Format A). Se è stata modificata a mano, viene salvata automaticamente accanto al font quando il font viene creato.
- **Anteprima.** La scheda «Anteprima» disegna un testo di esempio con il font e la dimensione scelti come lo dispone il motore, oppure mostra le pagine di texture generate. Si può cambiare lo zoom (1×–4×), mostrare i riquadri dei glifi, cambiare lo sfondo e passare il mouse su un glifo di una texture per vederne metriche e coordinate. Il testo di esempio è modificabile. L’anteprima segue l’impaginazione del motore, ma non tutti i suoi effetti (come il bagliore).
- **Opzioni DDS.** I file DDS possono essere DXT3 (predefinito, il formato dei font originali del gioco), DXT5 (bordi delle lettere un po’ più morbidi) o RGBA non compresso (senza perdite, quattro volte più grande). Viene scritta l’intera catena di mipmap.
- **Struttura per una mod.** Il risultato può essere salvato in una cartella separata col nome del font, oppure direttamente nella struttura della mod: `fonts/<lingua>/<nome>/` per DAT e TGA, `dds/fonts/<lingua>/<nome>/` per DDS.
- **Impostazioni, trascinamento, riga di comando.** Le impostazioni possono essere salvate in un file `.d3font` e ricaricate; l’ultima sessione viene ripristinata all’avvio successivo (`%APPDATA%\D3FontStudio\last.d3font`). Si possono trascinare file nella finestra: font (`.ttf`/`.otf`/`.ttc`), `.dat` per `placeAt`, tabelle `.map`/`.txt` e impostazioni `.d3font`. La finestra mostra il comando console equivalente alle impostazioni attuali, con un pulsante «Copia».
- **Correzioni.** Per i glifi che sporgono a sinistra dell’origine, l’originale aggiungeva il loro offset sinistro anche a `xSkip`, lasciando uno spazio in più dopo di essi nelle dimensioni piccole; ora è corretto. Il nome del font viene ancora troncato per stare nel DAT, ma l’avviso e i limiti ora sono corretti (17 caratteri per un nome dato, 16 per un nome preso dal file del font).
- **Compatibilità mantenuta.** Il formato DAT (20548 byte, 256 posizioni), i nomi delle texture (`<nome>_<pagina>_<dimensione>.tga/.dds`, `fontImage_<dimensione>.dat`), la logica di impaginazione e tutte le opzioni della riga di comando della v1.2 funzionano come prima. Il risultato è stato verificato in Doom 3.
- **Codice sorgente.** Il codice è molto più compatto dell’originale: 11 file in `src\` invece di circa 40, senza librerie né wrapper DevIL. Un unico nucleo serve sia la versione console sia quella grafica.

### Contenuto del pacchetto

```
D3FontStudio.exe               versione grafica
ExportUnicodeFontToDoom3.exe   versione console (compatibile con la v1.2)
LICENSE                        testo della licenza GNU GPL v3
source\
  build.sh                     script di compilazione (MSYS2 / MinGW-w64)
  src\core\                    nucleo comune: rasterizzazione FreeType, scrittura TGA/DDS/DAT, codepage, traduzioni
  src\cli\                     interfaccia console
  src\gui\                     interfaccia Windows
  third_party\freetype-2.15.0\ sorgenti di FreeType 2.15.0 (con il suo LICENSE.TXT)
```

### Requisiti

Windows 7 o successivo, 32 o 64 bit. Entrambi gli eseguibili sono a 32 bit, collegati staticamente e non richiedono DLL o runtime aggiuntivi. L’interfaccia grafica tiene conto del ridimensionamento DPI.

### Usare D3 Font Studio

L’interfaccia parte in inglese; la lingua si sceglie nel menu «Lingua / Language» e viene ricordata. Al primo avvio la codifica segue la lingua di visualizzazione di Windows (Windows-1251 per il russo, Windows-1250 per polacco, ceco e ungherese, altrimenti Windows-1252), la cartella di destinazione è `Documenti\D3Fonts`, le dimensioni 12, 24 e 48 sono selezionate e l’output TGA è attivo.

**Scheda «Font e opzioni»**

- **File** — il font di partenza: inserire un percorso, premere «Sfoglia…» o trascinare un file nella finestra. Sotto sono mostrati la famiglia del font e quanti caratteri della codifica scelta mancano nel font.
- **Nome in gioco** — il nome del font nel gioco e il prefisso dei nomi delle texture: lettere latine, cifre e `_`, massimo 17 caratteri (16 se il font richiede 10 o più texture). Per i font originali di Doom 3 sono ad esempio `bank` (BankGothic), `micro` (Microgramma) e `an` (Arial). Il contatore accanto al campo mostra la lunghezza; i caratteri che non entrano vengono sostituiti con `_`.
- **Codifica** — quali 256 caratteri Unicode occupano le 256 posizioni del font. Per Doom 3 in russo si usa Windows-1251; per The Dark Mod ci sono i set `tdm-russian` e `tdm-latin` con le posizioni proprie di TDM.
- **Destinazione / Cartella** — dove scrivere il risultato. «Una cartella con il nome del font»: `<cartella>\<nome>\`. «Nel mod»: `<cartella>\fonts\<lingua>\<nome>\` e per i DDS `dds\fonts\<lingua>\<nome>\`, dove `<cartella>` è la radice della mod (per The Dark Mod la cartella della missione) e la lingua è la cartella che il gioco legge per quella lingua (`english`, `russian`, `polish`, `czech`, `hungarian`, `french`, `german`, `italian`, `spanish`; se ne può digitare anche un’altra).
- **Texture** — TGA e/o DDS e il formato DDS: DXT3 (come nel gioco), DXT5 o RGBA.
- **Dimensioni** — per impostazione predefinita sono spuntate 12, 24 e 48; se ne possono aggiungere altre (4–200) separate da spazi o virgole.
- **glyphScale** — «48 / dimensione (come vuole il gioco)» (predefinito nel programma) o «massima / dimensione (come l’originale)». Con 48 pt selezionati sono la stessa cosa.
- **Aspetto e impaginazione** — «Grassetto» (−128…256 in 1/64 di pixel; >0 più spesso, <0 più sottile); «Margine» (0–15 pixel vuoti in alto e a sinistra di ogni texture, ad es. per il bagliore del font Mason); «Impaginazione compatta» (glifi più ravvicinati; a 48 pt circa la metà delle texture); «Alta risoluzione (hirez)» (texture 512×512 con glifi di dimensione doppia; le misure a schermo non cambiano); xOffsetFix (font — sposta tutto il font, predefinito; glyph — solo i glifi interessati; none — nessuna correzione); «Offset come l’originale» (per compatibilità); «Senza avvisi sugli offset»; «Contorni» (nitidi / morbidi).
- **Avanzate** — «Numero prima texture» (`-startFileNumber`, per integrare un font esistente); `placeAt (DAT)` — sperimentale: prende le posizioni dei glifi da un file DAT esistente (una sola dimensione, di solito con hirez). Il pulsante «Nome e dimensione dal DAT» prende nome del font e dimensione in punti dal file DAT scelto.

I suggerimenti dei controlli indicano l’equivalente di ogni opzione nella riga di comando.

**Scheda «Tabella caratteri»**

Scegliere una codifica o caricare un file `.map`. La griglia mostra tutti i 256 codici di byte. Fare clic su una cella per modificarla a destra: inserire un carattere o il suo codice Unicode esadecimale e premere «Applica», oppure rimuovere il carattere (Canc) / ripristinarlo dalla codifica. «Salva map…» scrive un file `.map` in formato Format A. Se la tabella è stata modificata a mano, viene salvata come `<cartella di destinazione>\<nome>.map` alla creazione del font, e la riga di comando mostrata nella finestra fa riferimento a quel file.

**Scheda «Anteprima»**

Premere «Anteprima» (o il pulsante Anteprima in basso) per creare un’anteprima con le impostazioni attuali. Scegliere la dimensione; «Testo» mostra il testo di esempio disegnato come nel gioco (il testo si modifica nel campo sopra l’area di disegno), «Texture» mostra le pagine generate. Si può scegliere lo zoom 1×–4×, mostrare i riquadri, cambiare lo sfondo (scuro, chiaro, scacchiera) e passare il mouse su un glifo di una texture per vederne codice byte, Unicode, dimensione, `top`, `xSkip` e nome della texture. I riquadri rossi nel testo indicano caratteri assenti dalla codifica scelta.

**Creare il font e aggiungerlo al gioco**

Premere «Crea font» (in basso a destra). Se la cartella di destinazione contiene già questo font, il programma chiede conferma prima di sovrascrivere. Dopo l’esportazione propone di aprire la cartella dei risultati. Una tabella caratteri modificata a mano viene salvata accanto al font come `<nome>.map`.

- Struttura per una mod: `<radice mod>\fonts\<lingua>\<nome>\fontImage_<dimensione>.dat` e i file TGA, i DDS in `<radice mod>\dds\fonts\<lingua>\<nome>\`. In Doom 3 la cartella base è `base\`, in The Dark Mod è la cartella della missione (o un `.pk4` al suo interno).
- Un `.pk4` è un normale archivio zip: metterci dentro le cartelle `fonts` e `dds`.
- Per sostituire un font originale, inserire come nome in gioco il nome della sua cartella (in Doom 3: `an`, `bank`, `micro`) e la cartella della lingua che legge il gioco.
- Controllare il risultato nel gioco: l’anteprima segue l’impaginazione del motore, ma non tutti i suoi effetti.

### Versione console

```
ExportUnicodeFontToDoom3.exe <file font> (-unicodeMap <file> | -codepage <id>) [opzioni]
```

`-help`, `-?` o `-h` stampano l’aiuto. Gli interruttori possono iniziare con `-` o `/`. Esempi:

```
ExportUnicodeFontToDoom3.exe C:\fonts\Arial.ttf -codepage cp1251 -name an -textureFormat tga -textureFormat dds -out C:\game\base -modLayout russian
ExportUnicodeFontToDoom3.exe -listCodepages
```

| Opzione | Descrizione |
|---|---|
| `-size <pt>` | Dimensione in punti (4–200), ripetibile; predefinita 12, 24, 48. |
| `-name <name>` | Nome del font nel gioco e prefisso delle texture (massimo 17 caratteri). |
| `-xOffsetFix <none\|glyph\|font>` | Come trattare i glifi che sporgono a sinistra dell’origine; predefinito `font`. |
| `-textureFormat <tga\|dds>` | Formato texture, ripetibile; predefinito `tga`. |
| `-noXOffsetWarnings` | Non mostrare avvisi sull’offset X. |
| `-unicodeMap <file>` | Tabella caratteri in formato unicode.org «Format A». |
| `-startFileNumber <0..99>` | Numero della prima texture. |
| `-awayFromEdge <0..15>` | Pixel vuoti in alto e a sinistra di ogni texture. |
| `-compact` | Impaginazione compatta dei glifi. |
| `-hirez`, `-hires` | Texture 512×512 con glifi di dimensione doppia. |
| `-bolding <-128..256>` | Ispessisce (>0) o assottiglia (<0) i contorni, in 1/64 di pixel. |
| `-placeAt <DAT>`, `-inPlace <DAT>` | Sperimentale: prende le posizioni dei glifi da un DAT esistente. |
| `-codepage <id>` | **Nuovo.** Codifica integrata al posto di `-unicodeMap`. |
| `-listCodepages` | **Nuovo.** Elenca le codifiche integrate ed esce. |
| `-out <cartella>` | **Nuovo.** Cartella di destinazione di base; predefinita quella corrente. |
| `-modLayout <lingua>` | **Nuovo.** Scrive in `fonts/<lingua>/<nome>/` e `dds/fonts/<lingua>/<nome>/`. |
| `-ddsFormat <dxt3\|dxt5\|rgba>` | **Nuovo.** Formato DDS; predefinito `dxt3`. |
| `-engineScale` | **Nuovo.** `glyphScale = 48 / dimensione`; predefinito massima dimensione / dimensione. |
| `-legacyXOffset` | **Nuovo.** Misura gli offset sinistri sui codici 0–255 come il vecchio strumento. |
| `-lightHinting` | **Nuovo.** Forme delle lettere più morbide. |

Come la v1.2, la versione console per impostazione predefinita scrive nella cartella corrente, produce TGA e applica la regola originale per `glyphScale`.

### Compilare dai sorgenti

Serve MSYS2 con la toolchain MinGW-w64 (lo script usa di default il prefisso a 32 bit `i686-w64-mingw32-`; per il `mingw32` nativo di MSYS2 o un altro prefisso impostare `CROSS=`). I sorgenti di FreeType 2.15.0 sono già inclusi. Nella cartella `source` eseguire:

```
sh build.sh
```

Lo script compila una libreria FreeType statica ed entrambi i programmi in `source\bin`. Non servono DevIL né altre librerie di terze parti. Il codice è C++17 normale con API Win32, quindi può essere compilato anche con un altro compilatore (lo script è la compilazione di riferimento); i file di progetto Visual Studio non sono inclusi.

### Crediti e licenza

- ExportFontToDoom3 © Grant Davies, 2005.
- ExportUnicodeFontToDoom3 v1.2 — Geep, The Dark Mod, 2025–2026; basato su ExportFontToDoom3All256 e sul lavoro di Crispy e di altri collaboratori di TDM. Distribuito con la licenza open source di The Dark Mod (GPLv3 o successiva).
- FreeType 2.15.0 © The FreeType Project (www.freetype.org); vedi `source\third_party\freetype-2.15.0\LICENSE.TXT`. Portions of this software are copyright © 2026 The FreeType Project (www.freetype.org). All rights reserved.
- D3 Font Studio è distribuito con la GNU General Public License, versione 3 o successiva (GPL-3.0-or-later); il testo completo è nel file `LICENSE`.

---

## Español

D3 Font Studio convierte fuentes TrueType/OpenType (`.ttf`, `.otf`, `.ttc`) al formato de fuentes de mapa de bits de Doom 3 (2004) y The Dark Mod: un descriptor `.dat` y páginas de texturas `.tga`/`.dds`. Es una versión rediseñada de la utilidad de consola **ExportUnicodeFontToDoom3 v1.2** de Geep (The Dark Mod), que a su vez procede de **ExportFontToDoom3** de Grant Davies (2005).

El paquete contiene dos programas compilados a partir del mismo núcleo:

- **D3FontStudio.exe** — versión gráfica (Windows, versión 1.2);
- **ExportUnicodeFontToDoom3.exe** — versión de consola (cabecera v2.0), compatible con la v1.2 en las opciones de línea de comandos y ampliada con nuevas opciones.

### Qué cambia respecto a la v1.2 original

- **Sin DLL externas.** El original necesitaba `DevIL.dll`, `ILU.dll` e `ILUT.dll` (DevIL 1.6.7) junto al ejecutable. DevIL ya no se usa: los archivos TGA, DDS y DAT los escribe el propio programa. FreeType se enlaza de forma estática y los ejecutables también se compilan de forma estática, así que cada programa es un único archivo `.exe` que no necesita DLL adicionales ni entorno de ejecución.
- **FreeType 2.15.0 en lugar de 2.2.1.** Los glifos se rasterizan con la versión actual de FreeType, por lo que los píxeles y las métricas de los glifos difieren de la herramienta antigua (para bien). En las fuentes TrueType se usa el auto-hinter propio de FreeType: la versión antigua podía perder los puntos de las «i» y «j» a 12 pt en fuentes como Microgramma. La nueva opción «Suavizado» permite elegir letras «nítidas» ajustadas a los píxeles (predeterminado, recomendado) o un suavizado «suave» (light hinting), más fiel a los contornos de la fuente.
- **Interfaz gráfica.** Tres pestañas: fuente y opciones, tabla de caracteres y vista previa. La interfaz está traducida a 9 idiomas (español, ruso, inglés, polaco, checo, húngaro, francés, alemán, italiano); por defecto se selecciona el inglés. Los mensajes de la versión de consola siguen en inglés.
- **Páginas de códigos integradas.** Ya no hace falta un archivo `unicodeMap` externo: hay 17 codificaciones integradas (Windows-1250/1251/1252/1253/1254/1257, ISO-8859-1/2/5/9/15/16, KOI8-R, KOI8-U, CP866 y dos conjuntos para The Dark Mod: `tdm-latin` y `tdm-russian`). Un archivo `unicodeMap` en formato «Format A» de unicode.org todavía se puede cargar, y la tabla se puede editar directamente en el programa.
- **Editor de la tabla de caracteres.** Las 256 casillas se muestran en una cuadrícula: blancas — el carácter está en la fuente, rojas — falta en la fuente, amarillas — cambiado a mano, grises — sin usar. Para la casilla seleccionada se puede introducir un carácter o su código Unicode hexadecimal, quitarlo o restaurarlo desde la codificación. La tabla se puede cargar y guardar como archivo `.map` (Format A). Si se ha cambiado a mano, se guarda automáticamente junto a la fuente al crearla.
- **Vista previa.** La pestaña «Vista previa» dibuja un texto de ejemplo con la fuente y el tamaño elegidos tal como lo coloca el motor, o muestra las páginas de texturas generadas. Se puede cambiar el zoom (1×–4×), mostrar los marcos de los glifos, cambiar el fondo y pasar el ratón sobre un glifo de una textura para ver sus métricas y coordenadas. El texto de ejemplo se puede editar. La vista previa sigue la maquetación del motor, pero no todos sus efectos (como el resplandor).
- **Opciones DDS.** Los archivos DDS pueden ser DXT3 (predeterminado, el formato de las fuentes originales del juego), DXT5 (bordes de las letras algo más suaves) o RGBA sin comprimir (sin pérdidas, cuatro veces más grande). Se escribe la cadena completa de mipmaps.
- **Estructura para un mod.** El resultado se puede guardar en una carpeta separada con el nombre de la fuente o directamente en la estructura del mod: `fonts/<idioma>/<nombre>/` para DAT y TGA, `dds/fonts/<idioma>/<nombre>/` para DDS.
- **Ajustes, arrastrar y soltar, línea de comandos.** Los ajustes se pueden guardar en un archivo `.d3font` y cargar desde él; la última sesión se restaura al siguiente inicio (`%APPDATA%\D3FontStudio\last.d3font`). Se pueden soltar archivos en la ventana: fuentes (`.ttf`/`.otf`/`.ttc`), `.dat` para `placeAt`, tablas `.map`/`.txt` y ajustes `.d3font`. La ventana muestra el comando de consola equivalente a los ajustes actuales, con un botón «Copiar».
- **Correcciones.** Para los glifos que sobresalen a la izquierda del origen, el original sumaba también su desplazamiento izquierdo a `xSkip`, lo que dejaba un hueco extra tras ellos en tamaños pequeños; está corregido. El nombre de la fuente se sigue recortando para caber en el DAT, pero el aviso y los límites ahora son correctos (17 caracteres para un nombre dado, 16 para un nombre tomado del archivo de fuente).
- **Compatibilidad conservada.** El formato DAT (20548 bytes, 256 posiciones), los nombres de textura (`<nombre>_<página>_<tamaño>.tga/.dds`, `fontImage_<tamaño>.dat`), la lógica de empaquetado y todas las opciones de línea de comandos de la v1.2 funcionan igual que antes. El resultado se comprobó en Doom 3.
- **Código fuente.** El código es mucho más pequeño que el original: 11 archivos en `src\` en lugar de unos 40, sin bibliotecas ni envoltorios DevIL. Un mismo núcleo sirve a la versión de consola y a la gráfica.

### Contenido del paquete

```
D3FontStudio.exe               versión gráfica
ExportUnicodeFontToDoom3.exe   versión de consola (compatible con la v1.2)
LICENSE                        texto de la licencia GNU GPL v3
source\
  build.sh                     script de compilación (MSYS2 / MinGW-w64)
  src\core\                    núcleo común: rasterizado FreeType, escritura TGA/DDS/DAT, páginas de códigos, traducciones
  src\cli\                     interfaz de consola
  src\gui\                     interfaz de Windows
  third_party\freetype-2.15.0\ código fuente de FreeType 2.15.0 (con su LICENSE.TXT)
```

### Requisitos

Windows 7 o posterior, de 32 o 64 bits. Ambos ejecutables son de 32 bits, están enlazados estáticamente y no necesitan DLL ni entorno de ejecución adicionales. La interfaz gráfica tiene en cuenta el escalado DPI.

### Cómo usar D3 Font Studio

La interfaz se inicia en inglés; el idioma se elige en el menú «Idioma / Language» y se recuerda. En el primer inicio la página de códigos sigue el idioma de interfaz de Windows (Windows-1251 para ruso, Windows-1250 para polaco, checo y húngaro, Windows-1252 en otro caso), la carpeta de salida es `Documentos\D3Fonts`, están marcados los tamaños 12, 24 y 48 y la salida TGA está activada.

**Pestaña «Fuente y opciones»**

- **Archivo** — la fuente de origen: escriba una ruta, pulse «Examinar…» o arrastre un archivo a la ventana. Debajo se muestran la familia de la fuente y cuántos caracteres de la página de códigos elegida faltan en la fuente.
- **En el juego** — el nombre de la fuente en el juego y el prefijo de los nombres de textura: letras latinas, cifras y `_`, hasta 17 caracteres (16 si la fuente necesita 10 texturas o más). Para las fuentes originales de Doom 3 son, por ejemplo, `bank` (BankGothic), `micro` (Microgramma) y `an` (Arial). El contador junto al campo muestra la longitud; los caracteres que no caben se sustituyen por `_`.
- **Codificación** — qué 256 caracteres Unicode ocupan las 256 posiciones de la fuente. Para Doom 3 en ruso se usa Windows-1251; para The Dark Mod están los conjuntos `tdm-russian` y `tdm-latin` con las posiciones propias de TDM.
- **Salida / Carpeta** — dónde escribir el resultado. «Una carpeta con el nombre de la fuente»: `<carpeta>\<nombre>\`. «Al mod»: `<carpeta>\fonts\<idioma>\<nombre>\` y para DDS `dds\fonts\<idioma>\<nombre>\`, donde `<carpeta>` es la raíz del mod (en The Dark Mod, la carpeta de su misión) e idioma es la carpeta que el juego lee para ese idioma (`english`, `russian`, `polish`, `czech`, `hungarian`, `french`, `german`, `italian`, `spanish`; también se puede escribir otro).
- **Texturas** — TGA y/o DDS, y el formato DDS: DXT3 (como en el juego), DXT5 o RGBA.
- **Tamaños** — por defecto están marcados 12, 24 y 48; se pueden añadir otros (4–200) separados por espacios o comas.
- **glyphScale** — «48 / tamaño (lo que espera el juego)» (predeterminado en el programa) o «mayor / tamaño (como el original)». Con 48 pt marcados son lo mismo.
- **Aspecto y empaquetado** — «Grosor» (−128…256 en 1/64 de píxel; >0 más grueso, <0 más fino); «Margen» (0–15 píxeles vacíos arriba y a la izquierda de cada textura, p. ej. para el halo de la fuente Mason); «Empaquetado compacto» (glifos más juntos; a 48 pt aproximadamente la mitad de texturas); «Alta resolución (hirez)» (texturas 512×512 con glifos del doble de tamaño; las medidas en pantalla no cambian); xOffsetFix (font — desplazar toda la fuente, predeterminado; glyph — solo los glifos afectados; none — sin corrección); «Desfase como el original» (para compatibilidad); «Sin avisos de desfase»; «Suavizado» (nítido / suave).
- **Avanzado** — «Primer número de textura» (`-startFileNumber`, para complementar una fuente existente); `placeAt (DAT)` — experimental: toma las posiciones de los glifos de un archivo DAT existente (un solo tamaño, normalmente con hirez). El botón «Nombre y tamaño del DAT» toma el nombre de la fuente y el tamaño en puntos del archivo DAT elegido.

La ayuda emergente de los controles indica el equivalente de cada opción en la línea de comandos.

**Pestaña «Tabla de caracteres»**

Elija una codificación o cargue un archivo `.map`. La cuadrícula muestra los 256 códigos de byte. Haga clic en una casilla para editarla a la derecha: introduzca un carácter o su código Unicode hexadecimal y pulse «Aplicar», o quite el carácter (Supr) / restáurelo desde la codificación. «Guardar map…» escribe un archivo `.map` en formato Format A. Si la tabla se ha editado a mano, se guarda como `<carpeta de salida>\<nombre>.map` al crear la fuente, y la línea de comandos que se muestra en la ventana hace referencia a ese archivo.

**Pestaña «Vista previa»**

Pulse «Vista previa» (o el botón Vista previa de abajo) para crear una vista previa con los ajustes actuales. Elija el tamaño; «Texto» muestra el texto de ejemplo dibujado como en el juego (el texto se edita en el campo sobre el área de dibujo), «Texturas» muestra las páginas generadas. Se puede elegir el zoom 1×–4×, mostrar los marcos, cambiar el fondo (oscuro, claro, cuadros) y pasar el ratón sobre un glifo de una textura para ver su código de byte, Unicode, tamaño, `top`, `xSkip` y nombre de textura. Los marcos rojos en el texto señalan caracteres que no están en la codificación elegida.

**Crear la fuente y añadirla al juego**

Pulse «Crear fuente» (abajo a la derecha). Si la carpeta de destino ya contiene esta fuente, el programa pide confirmación antes de sobrescribir. Tras la exportación ofrece abrir la carpeta de salida. Una tabla de caracteres modificada a mano se guarda junto a la fuente como `<nombre>.map`.

- Estructura para un mod: `<raíz del mod>\fonts\<idioma>\<nombre>\fontImage_<tamaño>.dat` y los archivos TGA, y los DDS en `<raíz del mod>\dds\fonts\<idioma>\<nombre>\`. En Doom 3 la carpeta base es `base\`; en The Dark Mod, la carpeta de la misión (o un `.pk4` dentro de ella).
- Un `.pk4` es un archivo zip normal: empaquete en él las carpetas `fonts` y `dds`.
- Para sustituir una fuente original, ponga como nombre en el juego el nombre de su carpeta (en Doom 3: `an`, `bank`, `micro`) y la carpeta del idioma que lee el juego.
- Compruebe el resultado en el juego: la vista previa sigue la maquetación del motor, pero no todos sus efectos.

### Versión de consola

```
ExportUnicodeFontToDoom3.exe <archivo de fuente> (-unicodeMap <archivo> | -codepage <id>) [opciones]
```

`-help`, `-?` o `-h` muestran la ayuda. Los interruptores pueden empezar por `-` o `/`. Ejemplos:

```
ExportUnicodeFontToDoom3.exe C:\fonts\Arial.ttf -codepage cp1251 -name an -textureFormat tga -textureFormat dds -out C:\game\base -modLayout russian
ExportUnicodeFontToDoom3.exe -listCodepages
```

| Opción | Descripción |
|---|---|
| `-size <pt>` | Tamaño en puntos (4–200), repetible; predeterminado 12, 24, 48. |
| `-name <name>` | Nombre de la fuente en el juego y prefijo de las texturas (máximo 17 caracteres). |
| `-xOffsetFix <none\|glyph\|font>` | Cómo tratar los glifos que sobresalen a la izquierda del origen; predeterminado `font`. |
| `-textureFormat <tga\|dds>` | Formato de textura, repetible; predeterminado `tga`. |
| `-noXOffsetWarnings` | No mostrar avisos de desfase en X. |
| `-unicodeMap <archivo>` | Tabla de caracteres en formato «Format A» de unicode.org. |
| `-startFileNumber <0..99>` | Número de la primera textura. |
| `-awayFromEdge <0..15>` | Píxeles vacíos arriba y a la izquierda de cada textura. |
| `-compact` | Empaquetado compacto de glifos. |
| `-hirez`, `-hires` | Texturas 512×512 con glifos del doble de tamaño. |
| `-bolding <-128..256>` | Engrosa (>0) o adelgaza (<0) los contornos, en 1/64 de píxel. |
| `-placeAt <DAT>`, `-inPlace <DAT>` | Experimental: toma las posiciones de los glifos de un DAT existente. |
| `-codepage <id>` | **Nuevo.** Página de códigos integrada en lugar de `-unicodeMap`. |
| `-listCodepages` | **Nuevo.** Muestra las páginas de códigos integradas y sale. |
| `-out <carpeta>` | **Nuevo.** Carpeta de salida base; por defecto la actual. |
| `-modLayout <idioma>` | **Nuevo.** Escribe en `fonts/<idioma>/<nombre>/` y `dds/fonts/<idioma>/<nombre>/`. |
| `-ddsFormat <dxt3\|dxt5\|rgba>` | **Nuevo.** Formato DDS; predeterminado `dxt3`. |
| `-engineScale` | **Nuevo.** `glyphScale = 48 / tamaño`; por defecto mayor tamaño / tamaño. |
| `-legacyXOffset` | **Nuevo.** Mide los desplazamientos izquierdos en los códigos 0–255 como la herramienta antigua. |
| `-lightHinting` | **Nuevo.** Formas de letra más suaves. |

Como la v1.2, la versión de consola escribe por defecto en la carpeta actual, genera TGA y aplica la regla original de `glyphScale`.

### Compilar desde el código fuente

Se necesita MSYS2 con la cadena de herramientas MinGW-w64 (el script usa por defecto el prefijo de 32 bits `i686-w64-mingw32-`; para el `mingw32` nativo de MSYS2 u otro prefijo, defina `CROSS=`). El código fuente de FreeType 2.15.0 ya está incluido. En la carpeta `source` ejecute:

```
sh build.sh
```

El script compila una biblioteca FreeType estática y ambos programas en `source\bin`. No hacen falta DevIL ni otras bibliotecas de terceros. El código es C++17 normal con la API Win32, así que puede compilarse también con otro compilador (el script es la compilación de referencia); no se incluyen archivos de proyecto de Visual Studio.

### Créditos y licencia

- ExportFontToDoom3 © Grant Davies, 2005.
- ExportUnicodeFontToDoom3 v1.2 — Geep, The Dark Mod, 2025–2026; basado en ExportFontToDoom3All256 y en el trabajo de Crispy y otros colaboradores de TDM. Se distribuye bajo la licencia de código abierto de The Dark Mod (GPLv3 o posterior).
- FreeType 2.15.0 © The FreeType Project (www.freetype.org); véase `source\third_party\freetype-2.15.0\LICENSE.TXT`. Portions of this software are copyright © 2026 The FreeType Project (www.freetype.org). All rights reserved.
- D3 Font Studio se distribuye bajo la GNU General Public License, versión 3 o posterior (GPL-3.0-or-later); el texto completo está en `LICENSE`.
