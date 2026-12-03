# smk37-dsp-lab

**[English](README.md)**

**M-VAVE SMK-37 Pro** için sesleri klavyeye yüklemeden önce bilgisayarında dene. Motor
[YANKI](https://github.com/anilalperoner/yanki-smk37-pro)'ninki: bir mono synth (testere / kare, detune edilmiş ikinci
osilatör, MS-20 tarzı çığlık atan alçak geçiren filtre, LFO, glide, filtre zarfı), süresi çevrilince ekoları bükülen
kirli bir space delay ve 16 makine efekti. Bir **partisyon** yazarsın, düz bir metin dosyası; laboratuvar onu motorda
çalıp WAV yazar.

```sh
make                                   # build/smk37-lab (Linux ya da macOS: bir C derleyicisi ve make)
build/smk37-lab scores/00-start-here.txt
```

```
# bir partisyon
set cutoff 0.5
set dly_fb 0.7
play A2 100 0.3 0.1
ramp cutoff 0.9 1.5
note A2 120
wait 1.5
off
```

Dil: [SCORES.tr.md](SCORES.tr.md).

## Dinle

`scores/` içindeki partisyonlardan, bu laboratuvarla çalındı:

| | |
|---|---|
| [bass glide](docs/audio/01-bass-glide.mp3) | bir bas hattı, vurgularda filtre zarfı |
| [filter scream](docs/audio/02-filter-scream.mp3) | cutoff süpürülüyor, sonra peak kendi kendine ötene kadar |
| [space delay](docs/audio/03-space-delay.mp3) | ekolar çınlarken delay süresi çevriliyor |
| [machine room](docs/audio/05-machine-room.mp3) | uğultu, çınlayan kabin, glitch'ler ve shepard tırmanışı, La minör |

## Neden

- **Flash'lamaktan hızlı.** Bir değişiklik, `make`, dinle: kurulum değil, saniyeler.
- **Aynı kod.** `engine/`, YANKI'nin `app/dsp/` klasörü, değiştirilmeden: platform çağrısı olmayan düz C, fm1-base'in
  matematiği (`vendor/fastmath.h`) üzerinde, o matematiğin istediği gibi `-ffp-contract=off` ile derleniyor; yani
  bilgisayar, klavyenin hesapladığını hesaplıyor.
- **Bozmak güvenli.** NaN'da durur, kırpılmayı partisyonun satırıyla bildirir.
- **Yüklemeden önce maliyet.** `make cpu` her efektin sese göre maliyetini yazar. Klavye bilgisayardan çok daha yavaş,
  oranlara bak: sesin iki katı tutan bir şey orada da ağırdır.

## Make

| | |
|---|---|
| `make` | laboratuvar |
| `make demos` | `scores/` içindeki her partisyon `build/wav/`'a |
| `make test` | aynısı; NaN ya da kırpılmada başarısız olur (CI bunu çalıştırır) |
| `make cpu` | her efektin sese göre maliyeti |

## Kendi sesin

1. **Parametrelerden bir ses:** `scores/00-start-here.txt`'i kopyala, değiştir, dinle. Beğendiğinde değerler
   YANKI'deki knob konumlarıdır.
2. **Yeni bir efekt ya da motorda bir değişiklik:** `engine/fx.c` ya da `engine/yk.c`'yi düzenle, onu gösteren bir
   partisyon ekle, `make test` ve `make cpu` çalıştır. Düz C'de kal (`malloc` yok, libm yok: `fastmath.h`; tamponlar
   `FX_POOL_CELLS` havuzunda).
3. **Klavyeye:** değişen `engine/` dosyalarını YANKI'nin `app/dsp/` klasörüne (ya da
   [hello-smk37](https://github.com/anilalperoner/hello-smk37) üzerindeki kendi firmware'ine) kopyala, derle, yükle
   ([smk37-switch](https://github.com/anilalperoner/smk37-switch)). Motorun RAM'i sabit: `YK_DLY_LEN` uzunluğunda bir
   delay hattı ve efektlerin `FX_POOL_CELLS` hücresi.

## Dosyalar

| Yol | Ne |
|---|---|
| `engine/yk.c`, `yk.h` | ses ve space delay'i (YANKI 0.6) |
| `engine/fx.c`, `fx.h` | 16 makine efekti |
| `vendor/fastmath.h` | fm1-base'in matematiği (Charles Vestal, MPL-2.0), `c8e0599` |
| `lab/lab.c` | partisyon çalar |
| `tools/cpu.c` | her efektin maliyeti |
| `scores/` | demolar ve başlangıç partisyonu |

## Emeği geçenler ve lisans

Anıl Öner ([aniloner.com](https://aniloner.com)). Filtre, V. Zavalishin'in *The Art of VA Filter Design*'ına göre.
`vendor/fastmath.h`, Charles Vestal'ın [fm1-base](https://github.com/charlesvestal/fm1-base)'inden. MPL-2.0
([LICENSE](LICENSE)). Resmi değildir, M-VAVE ile bağı yoktur.
