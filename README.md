# Güvenli Sollama — Ambulans için Akıllı Sollama Sistemi

BSM313 Nesnelerin İnterneti ve Uygulamaları dersi dönem projesi.

Virajlı ve düz yoldan oluşan bir maket üzerinde, sollamayı yapacak akıllı araç bir **ambulanstır**. Ambulans karşı şeritteki aracı algılar:

- Karşıdan araç **yoksa** ya da sollama yapılabilecek kadar **uzaktaysa** → ambulanstaki **LED yanar** (sollama uygun).
- Karşıdan gelen araç **yakınsa** → **LED yanmaz** (sollama yapılmaz).
- Sollama sadece **düz yolda** yapılır, virajda yapılmaz.

## Klasör yapısı

| Klasör | İçerik |
|---|---|
| `docs/` | İş modeli, iş paketleri, rapor ve sunum dosyaları |
| `devre/` | Devre şemaları ve bağlantı tabloları |
| `kod/` | Arduino kodları (her kod kendi klasöründe) |
| `maket/` | Maket ölçüleri, çizimleri ve fotoğrafları |

Her klasörde, oraya neyin konacağını anlatan bir `README.md` var.

