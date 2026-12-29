#!/usr/bin/env python3
"""
HopNote MCP Server (Model Context Protocol over stdio, JSON-RPC 2.0)
Zero external dependencies (Python 3 standard library only).

Tools provided:
  - hopnote_list_projects
  - hopnote_list_pages
  - hopnote_grep
  - hopnote_read_page (with 1-hop & 2-hop related pages)
  - hopnote_write_page (auto-saves revision to _hopnote.db before overwrite)
  - hopnote_list_revisions
  - hopnote_restore_revision

Environment variables:
  HOPNOTE_DIR : Directory containing hopnote.exe / hopnote.ini / notes/
                (defaults to <script_dir>/build if present, else <script_dir>)
"""

import configparser
import json
import os
import re
import sqlite3
import sys
import time
from pathlib import Path
from typing import Any, Dict, List, Optional, Tuple

PROTOCOL_VERSION = "2024-11-05"
SERVER_NAME = "hopnote-mcp"
SERVER_VERSION = "0.1.0"

SUPPORTED_EXTS = {".md", ".sb", ".scb", ".txt"}


def get_base_dir() -> Path:
    env = os.environ.get("HOPNOTE_DIR", "").strip()
    if env:
        return Path(env).expanduser().resolve()
    here = Path(__file__).resolve().parent
    if (here / "build" / "projects").is_dir() or (here / "build" / "notes").is_dir() or (here / "build" / "hopnote.ini").is_file():
        return here / "build"
    return here


def is_write_allowed(notes_dir: Path) -> bool:
    allow_env = os.environ.get("HOPNOTE_WRITE_PROJECTS", "").strip()
    if not allow_env:
        return True
    allowed = {x.strip().lower() for x in allow_env.split(",") if x.strip()}
    return notes_dir.name.lower() in allowed


def decode_text_auto(raw: bytes) -> str:
    if not raw:
        return ""
    if raw.startswith(b"\xff\xfe"):
        return raw[2:].decode("utf-16-le", errors="replace")
    if raw.startswith(b"\xfe\xff"):
        return raw[2:].decode("utf-16-be", errors="replace")
    if raw.startswith(b"\xef\xbb\xbf"):
        return raw[3:].decode("utf-8", errors="replace")
    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError:
        pass
    try:
        return raw.decode("cp932")
    except UnicodeDecodeError:
        return raw.decode("utf-8", errors="replace")


def read_ini(base_dir: Path) -> Dict[str, str]:
    ini_path = base_dir / "hopnote.ini"
    out: Dict[str, str] = {}
    if not ini_path.is_file():
        return out
    try:
        text = decode_text_auto(ini_path.read_bytes())
        cp = configparser.ConfigParser(interpolation=None)
        cp.read_string(text)
        sec = "hopnote" if cp.has_section("hopnote") else ("cosense" if cp.has_section("cosense") else None)
        if sec:
            for k, v in cp.items(sec):
                out[k.lower()] = v.strip()
    except Exception:
        pass
    return out


def list_projects(base_dir: Path) -> Tuple[List[Dict[str, str]], str]:
    ini = read_ini(base_dir)
    seen = set()
    projects: List[Dict[str, str]] = []

    def add(p: Path) -> None:
        try:
            rp = str(p.resolve())
        except Exception:
            rp = str(p)
        key = rp.lower()
        if key in seen:
            return
        seen.add(key)
        projects.append({"name": p.name or rp, "dir": rp})

    proj_root = base_dir / "projects"
    add(proj_root / "draft")
    if (base_dir / "notes").is_dir():
        add(base_dir / "notes")
    if proj_root.is_dir():
        for child in sorted(proj_root.iterdir()):
            if child.is_dir() and not child.name.startswith(".") and not (child / "_vault.hnv").is_file():
                add(child)

    try:
        cnt = int(ini.get("projectcount", "0"))
    except ValueError:
        cnt = 0
    for i in range(min(cnt, 64)):
        pstr = ini.get(f"project{i}", "")
        if pstr and Path(pstr).is_dir():
            add(Path(pstr))

    active = ini.get("notesdir", "")
    if active and Path(active).is_dir():
        add(Path(active))
        active_dir = str(Path(active).resolve())
    else:
        active_dir = str((base_dir / "notes").resolve())
    return projects, active_dir


def resolve_project_dir(base_dir: Path, project: Optional[str]) -> Path:
    projects, active_dir = list_projects(base_dir)
    if not project:
        return Path(active_dir)
    # Exact path?
    cand = Path(project).expanduser()
    if cand.is_dir():
        return cand.resolve()
    # Match by project name (case-insensitive)
    for pr in projects:
        if pr["name"].lower() == project.lower():
            return Path(pr["dir"])
    # Fallback to projects/<name>
    return (base_dir / "projects" / project).resolve()


def extract_title_and_links(body: str, fallback_title: str) -> Tuple[str, List[str]]:
    lines = body.splitlines()
    title = fallback_title
    if lines:
        first = lines[0].strip()
        m = re.match(r"^#+\s+(.*)$", first)
        if m:
            first = m.group(1).strip()
        if first:
            title = first

    links: List[str] = []
    seen = {title.lower()}
    in_fence = False

    def add_link(tok: str) -> None:
        tok = tok.strip()
        if not tok or tok.lower() in seen:
            return
        if tok.lower().startswith(("http://", "https://", "./_assets/", "_assets/")):
            return
        if re.search(r"\.(png|jpe?g|webp|bmp|gif)$", tok, re.I):
            return
        seen.add(tok.lower())
        links.append(tok)

    for line in lines[1:]:
        s = line.lstrip()
        if s.startswith("```"):
            in_fence = not in_fence
            continue
        if in_fence:
            continue
        # [[folder/Title#Heading|Alias]]
        for m in re.finditer(r"\[\[([^\]]+)\]\]", line):
            raw = m.group(1).split("|", 1)[0].split("#", 1)[0]
            if "/" in raw:
                raw = raw.rsplit("/", 1)[-1]
            if "\\" in raw:
                raw = raw.rsplit("\\", 1)[-1]
            add_link(raw)
        # [Cosense Link] (skip ![...](...), [...](...), checkboxes, decorations)
        for m in re.finditer(r"(?<![!\[])\[([^\[\]]+)\](?!\()", line):
            inner = m.group(1)
            if inner in (" ", "x", "X"):
                continue
            if inner and inner[0] in "*/-_" and " " in inner:
                continue
            add_link(inner)
        # #tag
        for m in re.finditer(r"(?:^|\s)#([^\s#\[\]]+)", line):
            add_link(m.group(1))

    return title, links


def load_pages(notes_dir: Path) -> List[Dict[str, Any]]:
    pages: List[Dict[str, Any]] = []
    if not notes_dir.is_dir():
        return pages
    for entry in sorted(notes_dir.iterdir()):
        if not entry.is_file():
            continue
        if entry.name.startswith("_") or entry.name.startswith("."):
            continue
        if entry.suffix.lower() not in SUPPORTED_EXTS:
            continue
        try:
            body = decode_text_auto(entry.read_bytes())
            st = entry.stat()
            title, links = extract_title_and_links(body, entry.stem)
            pages.append({
                "filename": entry.name,
                "path": str(entry),
                "title": title,
                "body": body,
                "updated": int(st.st_mtime),
                "links": links,
                "links_lower": {x.lower() for x in links},
            })
        except Exception:
            continue
    return pages


def compute_hops(pages: List[Dict[str, Any]], target_idx: int) -> Dict[str, Any]:
    pg = pages[target_idx]
    t_low = pg["title"].lower()
    out_set = pg["links_lower"]

    hop1_titles: List[str] = []
    hop1_indices = set()
    for i, other in enumerate(pages):
        if i == target_idx:
            continue
        if other["title"].lower() in out_set or t_low in other["links_lower"]:
            hop1_indices.add(i)
            hop1_titles.append(other["title"])

    hop2_groups: Dict[str, List[str]] = {}
    for hub in pg["links"]:
        h_low = hub.lower()
        rel: List[str] = []
        for i, other in enumerate(pages):
            if i == target_idx or i in hop1_indices:
                continue
            if h_low in other["links_lower"] or other["title"].lower() == h_low:
                rel.append(other["title"])
        if rel:
            hop2_groups[hub] = rel[:20]

    return {"hop1": hop1_titles[:50], "hop2": hop2_groups}


def open_hopnote_db(notes_dir: Path) -> Optional[sqlite3.Connection]:
    db_path = notes_dir / "_hopnote.db"
    try:
        notes_dir.mkdir(parents=True, exist_ok=True)
        conn = sqlite3.connect(str(db_path), timeout=3.0)
        conn.execute("PRAGMA journal_mode=WAL;")
        conn.execute("PRAGMA synchronous=NORMAL;")
        conn.execute(
            "CREATE TABLE IF NOT EXISTS pages ("
            "  filename TEXT PRIMARY KEY, title TEXT NOT NULL, body TEXT NOT NULL,"
            "  updated INTEGER NOT NULL, deleted INTEGER NOT NULL DEFAULT 0);"
        )
        conn.execute(
            "CREATE TABLE IF NOT EXISTS revisions ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT, filename TEXT NOT NULL,"
            "  title TEXT NOT NULL, body TEXT NOT NULL, saved_at INTEGER NOT NULL, reason TEXT NOT NULL);"
        )
        try:
            conn.execute(
                "CREATE VIRTUAL TABLE IF NOT EXISTS pages_fts USING fts5("
                "  filename UNINDEXED, title, body, tokenize='trigram');"
            )
        except sqlite3.OperationalError:
            pass
        return conn
    except Exception:
        return None


def safe_filename(title: str, ext: str = ".md") -> str:
    clean = re.sub(r'[\\/:*?"<>|\x00-\x1f]', "_", title).strip(" .")
    if not clean:
        clean = "Untitled"
    return clean + ext


# ---------------------------------------------------------------------------
# MCP Tool Implementations
# ---------------------------------------------------------------------------

def tool_list_projects(args: Dict[str, Any]) -> Dict[str, Any]:
    base_dir = get_base_dir()
    projects, active = list_projects(base_dir)
    return {"active_dir": active, "projects": projects}


def tool_list_pages(args: Dict[str, Any]) -> Dict[str, Any]:
    notes_dir = resolve_project_dir(get_base_dir(), args.get("project"))
    pages = load_pages(notes_dir)
    pages.sort(key=lambda p: p["updated"], reverse=True)
    limit = max(1, min(int(args.get("limit", 100)), 500))
    items = []
    for p in pages[:limit]:
        lines = [ln.strip() for ln in p["body"].splitlines()[1:] if ln.strip()]
        snippet = " ".join(lines)[:140]
        items.append({
            "title": p["title"],
            "filename": p["filename"],
            "updated": time.strftime("%Y-%m-%d %H:%M", time.localtime(p["updated"])),
            "link_count": len(p["links"]),
            "snippet": snippet,
        })
    return {"project_dir": str(notes_dir), "total": len(pages), "pages": items}


def tool_grep(args: Dict[str, Any]) -> Dict[str, Any]:
    query = (args.get("query") or "").strip()
    if not query:
        return {"error": "query is required"}
    notes_dir = resolve_project_dir(get_base_dir(), args.get("project"))
    case_sensitive = bool(args.get("case_sensitive", False))
    max_hits = max(1, min(int(args.get("max_hits", 80)), 500))

    terms = [t for t in re.split(r"[\s\u3000]+", query) if t]
    check_terms = terms if case_sensitive else [t.lower() for t in terms]

    pages = load_pages(notes_dir)
    by_fn = {p["filename"].lower(): p for p in pages}

    # Try FTS5 trigram pre-filter when any term has >= 3 chars
    candidate_pages = pages
    used_fts5 = False
    tri_terms = [t for t in terms if len(t) >= 3]
    if tri_terms and (notes_dir / "_hopnote.db").is_file():
        conn = open_hopnote_db(notes_dir)
        if conn:
            try:
                fts_q = " ".join('"' + t.replace('"', '""') + '"' for t in tri_terms)
                rows = conn.execute(
                    "SELECT filename FROM pages_fts WHERE pages_fts MATCH ?;", (fts_q,)
                ).fetchall()
                cands = [by_fn[r[0].lower()] for r in rows if r[0] and r[0].lower() in by_fn]
                if cands or rows == []:
                    candidate_pages = cands
                    used_fts5 = True
            except Exception:
                pass
            finally:
                conn.close()

    hits = []
    t0 = time.perf_counter()
    for p in candidate_pages:
        body = p["body"]
        body_chk = body if case_sensitive else body.lower()
        if not all(t in body_chk for t in check_terms):
            continue
        for lineno, line in enumerate(body.splitlines(), start=1):
            lchk = line if case_sensitive else line.lower()
            if all(t in lchk for t in check_terms):
                hits.append({
                    "title": p["title"],
                    "filename": p["filename"],
                    "line": lineno,
                    "text": line.strip()[:200],
                })
                if len(hits) >= max_hits:
                    break
        if len(hits) >= max_hits:
            break
    elapsed_ms = round((time.perf_counter() - t0) * 1000.0, 2)
    return {
        "project_dir": str(notes_dir),
        "query": query,
        "used_fts5": used_fts5,
        "elapsed_ms": elapsed_ms,
        "hit_count": len(hits),
        "hits": hits,
    }


def tool_read_page(args: Dict[str, Any]) -> Dict[str, Any]:
    target = (args.get("title") or args.get("filename") or "").strip()
    if not target:
        return {"error": "title or filename is required"}
    notes_dir = resolve_project_dir(get_base_dir(), args.get("project"))
    pages = load_pages(notes_dir)
    idx = -1
    for i, p in enumerate(pages):
        if p["title"].lower() == target.lower() or p["filename"].lower() == target.lower():
            idx = i
            break
    if idx < 0:
        return {"error": f"Page not found: {target}"}

    pg = pages[idx]
    hops = compute_hops(pages, idx)
    res: Dict[str, Any] = {
        "project_dir": str(notes_dir),
        "title": pg["title"],
        "filename": pg["filename"],
        "updated": time.strftime("%Y-%m-%d %H:%M", time.localtime(pg["updated"])),
        "body": pg["body"],
        "links": pg["links"],
        "hop1_related": hops["hop1"],
        "hop2_related": hops["hop2"],
    }
    if args.get("include_hop1_bodies"):
        by_title = {p["title"].lower(): p for p in pages}
        res["hop1_bodies"] = {
            t: by_title[t.lower()]["body"][:4000]
            for t in hops["hop1"][:10]
            if t.lower() in by_title
        }
    return res


def tool_write_page(args: Dict[str, Any]) -> Dict[str, Any]:
    title = (args.get("title") or "").strip()
    body = args.get("body")
    if not title or body is None:
        return {"error": "title and body are required"}
    notes_dir = resolve_project_dir(get_base_dir(), args.get("project"))
    if not is_write_allowed(notes_dir):
        return {"error": f"Write blocked for project '{notes_dir.name}' (HOPNOTE_WRITE_PROJECTS={os.environ.get('HOPNOTE_WRITE_PROJECTS', '')})"}
    notes_dir.mkdir(parents=True, exist_ok=True)
    pages = load_pages(notes_dir)

    existing = None
    for p in pages:
        if p["title"].lower() == title.lower() or p["filename"].lower() == title.lower():
            existing = p
            break

    filename = existing["filename"] if existing else safe_filename(title, ".md")
    file_path = notes_dir / filename
    old_body = existing["body"] if existing else None

    # Normalize CRLF for Windows HopNote compatibility
    norm_body = body.replace("\r\n", "\n").replace("\r", "\n").replace("\n", "\r\n")
    file_path.write_bytes(norm_body.encode("utf-8"))
    now = int(time.time())
    new_title, _ = extract_title_and_links(norm_body, Path(filename).stem)

    conn = open_hopnote_db(notes_dir)
    if conn:
        try:
            with conn:
                if old_body is not None and old_body != norm_body:
                    conn.execute(
                        "INSERT INTO revisions(filename, title, body, saved_at, reason) VALUES(?,?,?,?,?);",
                        (filename, existing["title"], old_body, now, "mcp_edit"),
                    )
                conn.execute(
                    "INSERT INTO pages(filename, title, body, updated, deleted) VALUES(?,?,?,?,0) "
                    "ON CONFLICT(filename) DO UPDATE SET title=excluded.title, body=excluded.body, "
                    "updated=excluded.updated, deleted=0;",
                    (filename, new_title, norm_body, now),
                )
                try:
                    conn.execute("DELETE FROM pages_fts WHERE filename = ?;", (filename,))
                    conn.execute(
                        "INSERT INTO pages_fts(filename, title, body) VALUES(?,?,?);",
                        (filename, new_title, norm_body),
                    )
                except sqlite3.OperationalError:
                    pass
        finally:
            conn.close()

    return {
        "ok": True,
        "action": "updated" if existing else "created",
        "title": new_title,
        "filename": filename,
        "path": str(file_path),
        "revision_saved": bool(old_body is not None and old_body != norm_body),
    }


def tool_list_revisions(args: Dict[str, Any]) -> Dict[str, Any]:
    notes_dir = resolve_project_dir(get_base_dir(), args.get("project"))
    conn = open_hopnote_db(notes_dir)
    if not conn:
        return {"error": "Could not open _hopnote.db"}
    limit = max(1, min(int(args.get("limit", 30)), 200))
    fn = (args.get("filename") or "").strip()
    try:
        if fn:
            rows = conn.execute(
                "SELECT id, saved_at, filename, title, reason, substr(body, 1, 160) "
                "FROM revisions WHERE filename = ? ORDER BY saved_at DESC, id DESC LIMIT ?;",
                (fn, limit),
            ).fetchall()
        else:
            rows = conn.execute(
                "SELECT id, saved_at, filename, title, reason, substr(body, 1, 160) "
                "FROM revisions ORDER BY saved_at DESC, id DESC LIMIT ?;",
                (limit,),
            ).fetchall()
        revs = [
            {
                "id": r[0],
                "saved_at": time.strftime("%Y-%m-%d %H:%M", time.localtime(r[1])),
                "filename": r[2],
                "title": r[3],
                "reason": r[4],
                "snippet": (r[5] or "").replace("\r", " ").replace("\n", " "),
            }
            for r in rows
        ]
        return {"project_dir": str(notes_dir), "revisions": revs}
    finally:
        conn.close()


def tool_restore_revision(args: Dict[str, Any]) -> Dict[str, Any]:
    rev_id = args.get("rev_id")
    if rev_id is None:
        return {"error": "rev_id is required"}
    notes_dir = resolve_project_dir(get_base_dir(), args.get("project"))
    if not is_write_allowed(notes_dir):
        return {"error": f"Restore blocked for project '{notes_dir.name}' (HOPNOTE_WRITE_PROJECTS={os.environ.get('HOPNOTE_WRITE_PROJECTS', '')})"}
    conn = open_hopnote_db(notes_dir)
    if not conn:
        return {"error": "Could not open _hopnote.db"}
    try:
        row = conn.execute(
            "SELECT filename, title, body FROM revisions WHERE id = ?;", (int(rev_id),)
        ).fetchone()
    finally:
        conn.close()
    if not row:
        return {"error": f"Revision not found: {rev_id}"}
    return tool_write_page({
        "project": args.get("project"),
        "title": row[1] or Path(row[0]).stem,
        "body": row[2],
    })


TOOLS = [
    {
        "name": "hopnote_list_projects",
        "description": "List available HopNote projects (folders) and the currently active project.",
        "inputSchema": {"type": "object", "properties": {}},
    },
    {
        "name": "hopnote_list_pages",
        "description": "List note pages in a HopNote project sorted by last updated time.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "project": {"type": "string", "description": "Optional project name or folder path (defaults to active project)."},
                "limit": {"type": "integer", "description": "Maximum pages to return (default 100)."},
            },
        },
    },
    {
        "name": "hopnote_grep",
        "description": "Fast full-text grep across all notes in a HopNote project (uses SQLite FTS5 trigram index when available).",
        "inputSchema": {
            "type": "object",
            "properties": {
                "query": {"type": "string", "description": "Space-separated AND search terms."},
                "project": {"type": "string", "description": "Optional project name or folder path."},
                "case_sensitive": {"type": "boolean", "description": "Case-sensitive search (default false)."},
                "max_hits": {"type": "integer", "description": "Maximum matching lines to return (default 80)."},
            },
            "required": ["query"],
        },
    },
    {
        "name": "hopnote_read_page",
        "description": "Read a HopNote page body along with its 1-hop and 2-hop related pages.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "title": {"type": "string", "description": "Page title or filename."},
                "project": {"type": "string", "description": "Optional project name or folder path."},
                "include_hop1_bodies": {"type": "boolean", "description": "Also include bodies of up to 10 directly linked 1-hop pages for deeper context."},
            },
            "required": ["title"],
        },
    },
    {
        "name": "hopnote_write_page",
        "description": "Create or update a HopNote page. Automatically backs up the previous body to SQLite _hopnote.db revisions before overwriting.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "title": {"type": "string", "description": "Page title (existing title to update, or new title to create)."},
                "body": {"type": "string", "description": "Full page text (line 1 should be the title or '# Title')."},
                "project": {"type": "string", "description": "Optional project name or folder path."},
            },
            "required": ["title", "body"],
        },
    },
    {
        "name": "hopnote_list_revisions",
        "description": "List saved revision backups and deleted pages stored in _hopnote.db.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "filename": {"type": "string", "description": "Optional filename filter."},
                "project": {"type": "string", "description": "Optional project name or folder path."},
                "limit": {"type": "integer", "description": "Maximum revisions to return (default 30)."},
            },
        },
    },
    {
        "name": "hopnote_restore_revision",
        "description": "Restore a previous revision from _hopnote.db by revision ID.",
        "inputSchema": {
            "type": "object",
            "properties": {
                "rev_id": {"type": "integer", "description": "Revision ID from hopnote_list_revisions."},
                "project": {"type": "string", "description": "Optional project name or folder path."},
            },
            "required": ["rev_id"],
        },
    },
]

TOOL_HANDLERS = {
    "hopnote_list_projects": tool_list_projects,
    "hopnote_list_pages": tool_list_pages,
    "hopnote_grep": tool_grep,
    "hopnote_read_page": tool_read_page,
    "hopnote_write_page": tool_write_page,
    "hopnote_list_revisions": tool_list_revisions,
    "hopnote_restore_revision": tool_restore_revision,
}


def send_msg(obj: Dict[str, Any]) -> None:
    sys.stdout.write(json.dumps(obj, ensure_ascii=False) + "\n")
    sys.stdout.flush()


def handle_request(req: Dict[str, Any]) -> None:
    req_id = req.get("id")
    method = req.get("method", "")
    params = req.get("params") or {}

    if method == "notifications/initialized" or req_id is None:
        return

    if method == "initialize":
        send_msg({
            "jsonrpc": "2.0",
            "id": req_id,
            "result": {
                "protocolVersion": PROTOCOL_VERSION,
                "capabilities": {"tools": {}},
                "serverInfo": {"name": SERVER_NAME, "version": SERVER_VERSION},
            },
        })
        return

    if method == "ping":
        send_msg({"jsonrpc": "2.0", "id": req_id, "result": {}})
        return

    if method == "tools/list":
        send_msg({"jsonrpc": "2.0", "id": req_id, "result": {"tools": TOOLS}})
        return

    if method == "tools/call":
        name = params.get("name", "")
        args = params.get("arguments") or {}
        handler = TOOL_HANDLERS.get(name)
        if not handler:
            send_msg({
                "jsonrpc": "2.0",
                "id": req_id,
                "error": {"code": -32601, "message": f"Unknown tool: {name}"},
            })
            return
        try:
            res = handler(args)
            send_msg({
                "jsonrpc": "2.0",
                "id": req_id,
                "result": {
                    "content": [{"type": "text", "text": json.dumps(res, ensure_ascii=False, indent=2)}],
                    "isError": "error" in res,
                },
            })
        except Exception as e:
            send_msg({
                "jsonrpc": "2.0",
                "id": req_id,
                "result": {
                    "content": [{"type": "text", "text": json.dumps({"error": str(e)}, ensure_ascii=False)}],
                    "isError": True,
                },
            })
        return

    send_msg({
        "jsonrpc": "2.0",
        "id": req_id,
        "error": {"code": -32601, "message": f"Method not found: {method}"},
    })


def main() -> None:
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            req = json.loads(line)
        except json.JSONDecodeError:
            continue
        handle_request(req)


if __name__ == "__main__":
    main()
