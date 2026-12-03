# Partisyon dili

**[English](SCORES.md)** · [README](README.tr.md)

Partisyon bir metin dosyası, her satırda bir komut. Satır başındaki ya da bir boşluktan sonra gelen `#` yorum başlatır
(`C#3` bir nota, yorum değil). Zaman sadece `wait` ve `play` ile geçer; diğer komutlar zaman almaz.

## Komutlar

| Komut | Ne yapar |
|---|---|
| `set AD DEĞER` | bir parametreyi ayarlar (aşağıda) |
| `ramp AD HEDEF SANİYE` | parametreyi şu anki değerinden `HEDEF`e, sonraki `SANİYE` boyunca götürür (knob çevirmek gibi) |
| `note NOTA [HIZ]` | nota başlar (hız 1..127, varsayılan 100); zaten basılı bir nota varsa legato, klavyedeki gibi |
| `off` | nota biter |
| `wait SANİYE` | o kadar süre çalar |
| `play NOTA HIZ SANİYE [ARA]` | `note`, `wait SANİYE`, `off`, `wait ARA` |
| `fx YUVA EFEKT on\|off [MİKTAR] [UÇ]` | 1..16 numaralı yuvaya bir makine efekti koyar; miktar 0..1 (knob'u), uç 0..1 (alt padi basılı: efekt en uçta) |
| `tempo BPM [GRID]` | tempo efektlerinin kilitlendiği tempo; grid vuruş cinsinden (0.25: onaltılık) |
| `key KÖK GAM` | perdeli efektlerin uyduğu ton: kök `C` … `B` (`C#`, `Eb` …), gam `all major minor harmonic phrygian dorian pentatonic blues` |
| `reset` | sesin parametreleri varsayılanlara döner |

Notalar: MIDI numarası (`45`) ya da adı (`A2`, `C#3`, `Eb1`; `C4` = 60).

Efektler yuva sırasıyla sesten sonra çalışır: zincir ses → yuva 1 → yuva 2 … → yuva 16. Bir efekt sadece bir
yuvada olabilir.

## Parametreler

Aksi yazmıyorsa her biri 0..1. Motor değişimleri yumuşatır, ani bir sıçrama tık yapmaz.

| Ad | | Varsayılan |
|---|---|---|
| `wave` | `saw`, `sqr`, `both` | saw |
| `detune` | ikinci osilatör birincinin üstünde: yavaş bir vuruştan bir oktava | 0 |
| `tune` | yarım ses | 0 |
| `oct` | eklenen oktav | 0 |
| `bend` | yarım ses | 0 |
| `glide` | portamento süresi | 0 |
| `cutoff` | 2 kutuplu alçak geçiren filtre | 0.55 |
| `peak` | rezonans; 1'e yakın kendi kendine öter | 0.35 |
| `env` | filtre zarfının ne kadar açtığı (hız daha da açar) | 0.45 |
| `flt_throw` | cutoff'a eklenen oktav (− aşağı, + yukarı) | 0 |
| `peak_add` | peak'e eklenen | 0 |
| `lfo_rate` | 0.05 … 40 Hz | 0.45 |
| `lfo_amt` | | 0 |
| `lfo_wave` | `tri`, `sqr` | tri |
| `lfo_to` | `pitch`, `filter` | pitch |
| `lfo_sync` | `on`: yeni nota LFO'yu baştan başlatır | off |
| `lfo_hz` | `lfo_rate` yerine Hz cinsinden LFO hızı (0: knob) | 0 |
| `dly_time` | space delay'in süresi (kayarak değişir: çevirmek ekoların perdesini büker) | 0.45 |
| `dly_fb` | geri besleme; 1 kendi kendine öter | 0.45 |
| `dly_level` | | 0.4 |
| `dly_samples` | `dly_time` yerine sample cinsinden delay süresi (0: knob) | 0 |
| `time_mul` | 0.5 / 1 / 2: delay süresi yarıya iner ya da ikiye katlanır (kayarak) | 1 |
| `throw` | `on`: her şey tam güçle delay'e | off |
| `freeze` | `on`: delay elindekini döngüye alır | off |
| `fb_max` | `on`: geri besleme sınırın ötesinde | off |
| `dry_kill` | `on`: sadece delay duyulur | off |

## Efektler

| Ad | | Knob'u |
|---|---|---|
| `hum` | toprak uğultusu | seviye |
| `whine` | bobin cızırtısı | yük |
| `brown` | voltaj düşmesi | düşüşler |
| `fan` | fan sesi | devir |
| `emi` | EMI sızıntısı, notalarla uyanır | patlamalar |
| `drift` | saat kayması | gezinme |
| `packet` | paket kaybı | kayıp |
| `underrun` | tampon boşalması: vızıltıya kadar yarılanan rulolar | hıçkırıklar |
| `ghost` | vocoder hayaleti: konuşmaya çalışan bir makine | gevezelik |
| `glitch` | glitch zamanlayıcısı | kaos |
| `reson` | rezonatör oda: kabin tonda çınlar | kabin |
| `doppler` | doppler geçişi | geçişler |
| `bitrot` | delay belleğinde bit çürümesi | çürüme |
| `markov` | markov ekosu | ekolar |
| `mimic` | taklitçi | mutasyon |
| `shepard` | tırmanan shepard ekoları | tırmanış |

## Ne yazdırır

```
build/wav/03-space-delay.wav  7.44 s  peak 0.72 (-2.8 dBFS)  rms -15.7 dBFS  0 clipped  engine 267 ns/sample on this computer
```

Çıkış kodu 0; 2 partisyonda hata (satırıyla), 3 motor NaN verdi, 4 çıkış kırpıldı (0 dBFS üstü).
