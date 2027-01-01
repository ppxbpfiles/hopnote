Win32ネイティブ設計
![icon](./image/Win32ネイティブ設計/icon.png)

> 「軽さは最大の機能である」— いつでも一瞬で開いて書けることが継続の鍵。

## なぜ純 C + Win32 なのか
- 起動が一瞬で、常駐させてもメモリ消費は **数MB〜十数MB**
- 外部ランタイム（Electron / WebView2 / .NET / Qt）に一切依存しない
- [[ローカルファースト]] なテキスト資産を10年後もそのまま開ける

```c
/* Win32 GDI ダブルバッファリングによる高速描画 */
HDC hMem = CreateCompatibleDC(hdc);
HBITMAP hbm = CreateCompatibleBitmap(hdc, cw, ch);
BitBlt(hdc, 0, 0, cw, ch, hMem, 0, 0, SRCCOPY);
```

- 関連: [[設計/アーキテクチャ]] [[設計/レンダリング]] [[設計/データ保存]]

#設計 #開発 #Win32
