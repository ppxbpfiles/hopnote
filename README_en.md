<p align="center">
  <img src="assets/logo.png" alt="HopNote Logo" width="820">
</p>

# <img src="assets/icon.png" alt="" width="30" align="absmiddle"> HopNote

**Language:** [日本語 (README.md)](README.md) | **English (README_en.md)**

A lightweight, native Win32 (C / GDI) local card-note environment with 2-hop links. Runs as a single portable executable without any browser engine or WebView.

## Key Features

- **One Page = One Plain Text File (`.md` / `.sb` / `.scb` / `.txt`)**
  - Saves notes as UTF-8 text files under `projects/` next to the executable (default: `projects/draft/`). You can choose the default extension (`.md` / `.sb` / `.txt`) from `Settings → Default File Format`; existing files keep their original extension.
  - On first launch, HopNote automatically creates **`projects/draft/` (inbox), `projects/memo/` (organized notes), `projects/ai/` (AI sandbox), and `projects/help/` (guide)**, and you can add as many project folders as you like.
  - Because notes are standard Markdown / text files, they work seamlessly with Obsidian, Emacs, VS Code, PPx, Markor, `grep`, and Git.
- **Dual Syntax: Markdown & Cosense (Scrapbox)**
  - **Links:** Cosense `[Link]`, Markdown/Wiki `[[Link]]` / `[[Link|Alias]]`, `#tag`, `[Label](URL)`
  - **Formatting:** `#`–`###` headings, `**bold**`, `~~strike~~`, `` `inline code` ``, plus Cosense `[* bold]`, `[** heading]`, `[*** large]`, `[/ italic]`, `[- strike]`, `[_ underline]`
  - **Lists & Outlining:** Leading spaces/tabs (`Tab` / `Shift+Tab` to indent/unindent) and Markdown `- ` / `* ` / `- [ ]` / `- [x]`
  - **Quotes & Code Blocks:** `> quote`, `code:filename`, and fenced ```` ``` ```` code blocks
  - **Inline Local Images:** `![alt](./image/<doc>/file.png)` and `[./image/<doc>/file.png]` (legacy `_assets/` paths are also supported)
- **Built-in Lightweight LaTeX Math Renderer**
  - Renders inline math (`$...$` and Cosense `[$ ...]`) and display math blocks (`$$...$$`) directly with GDI—no external tools or browser required, automatically adapting to all light/dark themes.
  - Supports fractions (`\frac`), roots (`\sqrt`, `\sqrt[n]`), sub/superscripts, big operators (`\sum`, `\prod`, `\int`), stretchy delimiters (`\left...\right`), matrices (`pmatrix`, `bmatrix`, `vmatrix`, `matrix`, `cases`), accents (`\hat`, `\bar`, `\vec`, `\tilde`, `\dot`), Greek letters, and common math symbols.
- **Full-Screen Monthly Calendar & Schedule Planner**
  - Switch between **Card Grid**, **Title List**, and **Monthly Calendar** from the toolbar or `View` menu.
  - Displays notes on each day cell by title date, howm date, or created/updated timestamp.
  - **Schedule Planner Mode:** Toggle between **`Show All`** and **`Schedule Only`** in the calendar header. Lines written in howm format (`[YYYY-MM-DD]@ schedule`, `! deadline`, `+ TODO`, `. done`) appear as color-coded chips on their dates.
  - Click `+` on any day cell (or double-click / right-click) to add a schedule, deadline, TODO, or dated note directly; right-click any schedule chip to toggle done/undone.
  - **Auto-Date Reassignment:** Click **`Auto-Date`** in the calendar header (or `Project → Reassign Dates from Note Body...`) to scan note titles/bodies (YAML frontmatter `date:`, `YYYY-MM-DD`, `YYYY/MM/DD`, `YYYY年M月D日`, etc.) and bulk-update file timestamps—automatically applied on Obsidian Vault import.
- **WYSIWYG Editing + Read View + 2-Hop Links**
  - Uses native Windows RichEdit (`msftedit.dll` / `riched20.dll`) with live styling and a formatting toolbar (`MD/Cosense`, `H1`, `H2`, `B`, `I`, `S`, `U`, `•`, `☑`, `>`, `</>`, `Link`, `#Tag`, `Img`, `Insert`, `Plan▾`, `↑`, `↓`, `File`, `Snip▾`, `?`, `Del`).
  - Defaults to clean **Read View**; double-click to edit, `Esc` to return.
  - Displays **1-hop** (direct links & backlinks) and **2-hop** (pages sharing links/tags) cards at the bottom of every page.
- **Search / Filter Bar with History & One-Click Clear**
  - Incremental multi-word AND search across titles, bodies, and tags, with optional **Migemo** romaji search.
  - Includes a **`×` clear button** and a **`▾` filter history dropdown** (`Alt+↓`), persisted in `hopnote.ini`, with individual deletion (submenu or `Shift+Click`) and clear-all.
- **Image Management & External Viewer**
  - Paste clipboard images with `Ctrl+V` or drag-and-drop image files into `image/<doc>/`.
  - Click images in preview or the bottom image strip to open them in your configured **External Image Viewer** (`Settings → Set External Image Viewer...`).
  - Right-click any image to **delete from the note only** or **delete from both the note and Store (disk file)** (warns if referenced by other pages).
  - Run `Project → Clean Unused Images from Store...` to find and remove orphaned images in `image/` and `_assets/`.
- **Japanese / English UI Switcher**
  - Switch the interface language instantly without restarting via **`Settings → Language / 言語 → English / 日本語`** (saved to `hopnote.ini`).
- **Fully Portable & Extensible**
  - Zero registry or `%APPDATA%` usage—everything lives alongside `hopnote.exe` with portable relative paths.
  - **9 Color Themes** (Light, Dark, Kami Cream, Kraft, Matcha, Sakura, Sora Grid, Bitter Choco, Classic 98) plus optional 90s 3D bevel style.
  - **Susie Plugin Support (`*.sph`)** for extra image formats (PSD, AVIF, PIC, MAG, etc.).
  - **Regex (`onigmo.dll` / `bregonig.dll`) & Migemo (`migemo.dll`)** auto-detection for ultra-fast full-text Grep (`Ctrl+Shift+F`).
- **Left Tree Pane, Trash, Encrypted Vault & SQLite FTS5**
  - Mailer-style tree pane (`Ctrl+Shift+L`) with **Pinned**, **Recent**, **All (`/` hierarchy)**, **Tags**, **By Month**, and **Trash** (one-click restore from SQLite revision history).
  - **Encrypted Vault Projects** (`Project → New Encrypted Vault Project...`): AES-256-GCM + PBKDF2-HMAC-SHA256 single-file container (`_vault.hnv`) via Windows `bcrypt.dll`—zero plaintext files on disk.
  - **Clipboard Auto-Watch, Sticky Pad & System Tray:** Global hotkeys (`Ctrl+Alt+V` quick scrap, `Ctrl+Alt+S` always-on-top sticky pad, `Ctrl+Alt+H` syntax cheatsheet, `Ctrl+Alt+I` snippet picker).
- **Rich Import & Export**
  - **Obsidian Vault Import** (folder hierarchy or split into projects, embeds, frontmatter tags, and automatic date reassignment)
  - **TextPack (`.textpack` / `.mdz`)** export & drag-and-drop import (TextBundle v2)
  - **Cosense JSON** import & export, **CSV** bulk import
  - **Single-File Portable HTML Export** for offline viewing & editing on mobile browsers, with JSON re-import back to PC.

## Main Keyboard Shortcuts

| Shortcut | Action |
| --- | --- |
| `Ctrl+K` / `/` | Focus search / filter bar (`Enter` opens or creates page, `Alt+↓` opens filter history) |
| `Ctrl+Shift+F` | Open ultra-fast full-text Grep window |
| `Ctrl+Shift+L` | Toggle left tree pane |
| `Ctrl+Shift+P` / `Ctrl+Alt+S` | Open desktop Sticky Pad (`Ctrl+Alt+S` is global) |
| `Ctrl+Alt+V` | Global hotkey: quick-scrap clipboard into a new note |
| `Ctrl+Alt+I` | Global hotkey: pick & paste snippet from `snippets/` |
| `Ctrl+Shift+T` | Open howm Reminder window (schedules & TODOs sorted by priority) |
| `Ctrl+Shift+D` | Insert `[YYYY-MM-DD]+ ` at caret |
| `Ctrl+Shift+O` | Open project folder in external filer |
| `Ctrl+N` / `Ctrl+Shift+N` | New page (`Ctrl+Shift+N` opens directly in external editor) |
| `Ctrl+E` / `Shift+Click` | Open page in external editor (auto-reloads on save) |
| `F1` / `Ctrl+/` / `Ctrl+Alt+H` | Toggle modeless syntax cheatsheet |
| `Ctrl+Click` / `F3` | Jump to `[Link]` / `#tag` under caret |
| `Tab` / `Shift+Tab` | Indent / unindent list line |
| `Alt+↑` / `Alt+↓` | Move current line or selected block up / down |
| `Ctrl+V` | Paste text or clipboard image |
| `Ctrl+S` | Save immediately (also auto-saves 450ms after typing stops) |
| `Alt+←` / `Alt+→` | Navigate back / forward |
| `Esc` | Return to Home view |
| `F5` | Reload current project folder |

## Command-Line Interface (CLI)

- `hopnote.exe --new-ext [Title]` (or `-ne`): Create a new page and open it directly in the configured external editor without showing the GUI.
- `hopnote.exe --new [Title]` (or `-n`): Create and open a new page in HopNote.
- `hopnote.exe --help` (or `-h` / `--cheatsheet`): Show the syntax cheatsheet window.
- `hopnote.exe -p <project name or folder path> ...`: Target a specific project.

## Building from Source (MinGW-w64)

```bash
make        # builds build/hopnote.exe
make dist   # creates dist/hopnote-v0.1.0.zip
```

## AI Integration (MCP Server: `mcp_server.py`)

HopNote includes a zero-dependency Python 3 **Model Context Protocol (MCP)** server (`mcp_server.py`) so AI clients (Antigravity, Claude Desktop, Cursor, Gemini CLI, etc.) can search, read (with 1-hop/2-hop context), and safely update notes with automatic revision backup in `_hopnote.db`.

```json
{
  "mcpServers": {
    "hopnote": {
      "command": "python3",
      "args": ["/path/to/hopnote/mcp_server.py"],
      "env": {
        "HOPNOTE_DIR": "/path/to/hopnote/build",
        "HOPNOTE_WRITE_PROJECTS": "ai"
      }
    }
  }
}
```
> Setting `HOPNOTE_WRITE_PROJECTS` to `ai` lets the AI read across all projects while restricting writes and restores strictly to `projects/ai/`.
