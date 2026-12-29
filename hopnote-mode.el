;;; hopnote-mode.el --- Minor mode to navigate & grep HopNote notes in Emacs -*- lexical-binding: t; -*-

;; Usage:
;;   (load "/path/to/hopnote/hopnote-mode.el")
;;   (add-hook 'markdown-mode-hook #'hopnote-mode)
;;   (add-hook 'text-mode-hook #'hopnote-mode)
;;
;; Keys (when hopnote-mode is active):
;;   C-c h f : Follow [Link] / [[Link]] / #tag under point (creates page if missing)
;;   C-c h g : Fast full-text grep via _hopnote.db (SQLite FTS5 on Emacs 29+) or rgrep
;;   C-c h l : Open a page in the current HopNote folder

(require 'subr-x)

(defgroup hopnote nil
  "HopNote integration for Emacs."
  :group 'convenience)

(defcustom hopnote-default-ext ".md"
  "Default file extension for newly created HopNote pages."
  :type 'string
  :group 'hopnote)

(defun hopnote--notes-dir ()
  "Return the active notes directory based on current buffer or `default-directory'."
  (file-name-as-directory
   (if buffer-file-name
       (file-name-directory buffer-file-name)
     default-directory)))

(defun hopnote--safe-filename (title)
  "Sanitize TITLE into a safe filename."
  (let ((s (replace-regexp-in-string "[\\\\/:*?\"<>|]" "_" (string-trim title))))
    (concat (if (string-empty-p s) "Untitled" s) hopnote-default-ext)))

(defun hopnote--extract-link-at-point ()
  "Extract [Link], [[Title|Alias]], or #tag at point."
  (save-excursion
    (let* ((line-start (line-beginning-position))
           (line-end (line-end-position))
           (pt (point))
           (line (buffer-substring-no-properties line-start line-end))
           (col (- pt line-start))
           (found nil))
      ;; 1. [[...]]
      (let ((pos 0))
        (while (and (not found) (string-match "\\[\\[\\([^]]+\\)\\]\\]" line pos))
          (if (and (<= (match-beginning 0) col) (<= col (match-end 0)))
              (let* ((raw (car (split-string (match-string 1 line) "[|#]")))
                     (base (file-name-nondirectory raw)))
                (setq found base))
            (setq pos (match-end 0)))))
      ;; 2. [...]
      (let ((pos 0))
        (while (and (not found) (string-match "\\[\\([^][]+\\)\\]" line pos))
          (if (and (<= (match-beginning 0) col) (<= col (match-end 0)))
              (let ((inner (match-string 1 line)))
                (unless (or (member inner '(" " "x" "X"))
                            (string-match-p "^[*/_-]+ " inner))
                  (setq found inner)))
            (setq pos (match-end 0)))))
      ;; 3. #tag
      (let ((pos 0))
        (while (and (not found) (string-match "\\(?:^\\|[ \t]\\)#\\([^ \t#\\[\\]]+\\)" line pos))
          (if (and (<= (match-beginning 1) col) (<= col (match-end 1)))
              (setq found (match-string 1 line))
            (setq pos (match-end 0)))))
      found)))

(defun hopnote-follow-link ()
  "Jump to the HopNote page referenced at point (creating it if needed)."
  (interactive)
  (let ((link (hopnote--extract-link-at-point)))
    (if (not link)
        (message "HopNote: no link at point")
      (let* ((dir (hopnote--notes-dir))
             (files (directory-files dir t "\\.\\(md\\|sb\\|scb\\|txt\\)\\'" t))
             (match (seq-find
                     (lambda (f)
                       (string-equal-ignore-case (file-name-base f) link))
                     files)))
        (if match
            (find-file match)
          (let ((new-path (expand-file-name (hopnote--safe-filename link) dir)))
            (find-file new-path)
            (when (= (buffer-size) 0)
              (insert "# " link "\n\n"))))))))

(defun hopnote-list-pages ()
  "Choose and open a HopNote page in the current folder."
  (interactive)
  (let* ((dir (hopnote--notes-dir))
         (files (seq-filter
                 (lambda (f) (not (string-prefix-p "_" (file-name-nondirectory f))))
                 (directory-files dir t "\\.\\(md\\|sb\\|scb\\|txt\\)\\'" t)))
         (alist (mapcar (lambda (f) (cons (file-name-base f) f)) files))
         (choice (completing-read "HopNote page: " alist nil nil)))
    (when (and choice (not (string-empty-p choice)))
      (let ((hit (assoc choice alist)))
        (if hit
            (find-file (cdr hit))
          (let ((new-path (expand-file-name (hopnote--safe-filename choice) dir)))
            (find-file new-path)
            (when (= (buffer-size) 0)
              (insert "# " choice "\n\n"))))))))

(defun hopnote-grep (query)
  "Search HopNote notes using SQLite FTS5 (_hopnote.db) on Emacs 29+ or `grep'."
  (interactive "sHopNote Grep: ")
  (let* ((dir (hopnote--notes-dir))
         (db-file (expand-file-name "_hopnote.db" dir)))
    (if (and (fboundp 'sqlite-open) (file-exists-p db-file) (>= (length query) 3))
        (let* ((db (sqlite-open db-file))
               (fts-q (mapconcat (lambda (w) (format "\"%s\"" (replace-regexp-in-string "\"" "\"\"" w)))
                                 (split-string query) " "))
               (rows (unwind-protect
                         (sqlite-select db "SELECT filename, title FROM pages_fts WHERE pages_fts MATCH ? LIMIT 100;" (list fts-q))
                       (sqlite-close db))))
          (if (null rows)
              (message "HopNote FTS5: no matches for %s" query)
            (let* ((alist (mapcar (lambda (r) (cons (format "%s (%s)" (cadr r) (car r)) (car r))) rows))
                   (sel (completing-read (format "HopNote FTS5 (%d): " (length rows)) alist nil t))
                   (fn (cdr (assoc sel alist))))
              (when fn
                (find-file (expand-file-name fn dir))
                (goto-char (point-min))
                (search-forward (car (split-string query)) nil t)))))
      (grep-find (format "grep -nHi -- %s %s*.md %s*.txt %s*.sb 2>/dev/null"
                         (shell-quote-argument query)
                         (shell-quote-argument dir)
                         (shell-quote-argument dir)
                         (shell-quote-argument dir))))))

(defun hopnote-cheatsheet ()
  "Display HopNote syntax & reminder cheatsheet in a side popup buffer."
  (interactive)
  (with-help-window "*HopNote Cheatsheet*"
    (princ "HopNote 記法チートシート (q で閉じる)\n")
    (princ "======================================\n\n")
    (princ "■ リンク & 2ホップリンク\n")
    (princ "  [ページ名]  /  [[ページ名]]  /  [[ページ名|表示名]]  /  #タグ\n\n")
    (princ "■ 見出し・装飾\n")
    (princ "  Markdown : # 大 / ## 中 / ### 小 / **太字** / *斜体* / ~~打消~~ / `コード`\n")
    (princ "  Cosense  : [*** 大] / [** 中] / [* 太字] / [/ 斜体] / [- 打消] / [_ 下線]\n\n")
    (princ "■ 箇条書き・引用・コード・画像\n")
    (princ "  - 箇条書き / - [ ] チェック / 行頭スペース\n")
    (princ "  > 引用 / ``` コードブロック / code:ファイル名\n")
    (princ "  画像: ![alt](./_assets/img.png) / [./_assets/img.png]\n\n")
    (princ "■ 予定・TODO (howm リマインダ)\n")
    (princ "  [YYYY-MM-DD]! 締切  /  @ 予定  /  + TODO  /  - 覚書  /  ~ 保留  /  . 完了\n")
    (princ "  >>> キーワード  (全文 Grep ジャンプ)\n\n")
    (princ "■ hopnote-mode キー\n")
    (princ "  C-c h f : リンク先へ移動 (なければ新規作成)\n")
    (princ "  C-c h g : 全文 Grep (_hopnote.db FTS5)\n")
    (princ "  C-c h l : ページ一覧から開く\n")
    (princ "  C-c h ? : このチートシート\n")))

(defvar hopnote-mode-map
  (let ((map (make-sparse-keymap)))
    (define-key map (kbd "C-c h f") #'hopnote-follow-link)
    (define-key map (kbd "C-c h g") #'hopnote-grep)
    (define-key map (kbd "C-c h l") #'hopnote-list-pages)
    (define-key map (kbd "C-c h ?") #'hopnote-cheatsheet)
    map)
  "Keymap for `hopnote-mode'.")

;;;###autoload
(define-minor-mode hopnote-mode
  "Minor mode for navigating and searching HopNote notes in Emacs."
  :lighter " HopNote"
  :keymap hopnote-mode-map)

(provide 'hopnote-mode)
;;; hopnote-mode.el ends here
