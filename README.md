# Pulsium

[English](README.en.md)

Pulsium; kablosuz fare, klavye, kulaklık ve oyun kolunun pil seviyesini ve bağlantı durumunu Windows görev çubuğunda, saatin yanında gösterir.

![Görev çubuğundaki gösterge](docs/taskbar.png)

- Her cihazın simgesi ve pil yüzdesi doğrudan görev çubuğunda durur.
- Tıklayınca tüm cihazların listesi ve ayarlar açılır.
- Pil azaldığında bir kez bildirim gönderir.
- Tek bir küçük `.exe` dosyasıdır. Kurulum, yönetici yetkisi ve ek çalışma zamanı gerektirmez.
- İnternete bağlanmaz, veri toplamaz.

## İçindekiler

- [Desteklenen cihazlar](#desteklenen-cihazlar)
- [Kurulum](#kurulum)
- [Kullanım](#kullanım)
- [Ayarlar](#ayarlar)
- [Kaynak tüketimi](#kaynak-tüketimi)
- [Sorun giderme](#sorun-giderme)
- [Kaldırma](#kaldırma)
- [Kaynaktan derleme](#kaynaktan-derleme)
- [Katkıda bulunma](#katkıda-bulunma)
- [Lisans](#lisans)

## Desteklenen cihazlar

64 bit Windows 10 veya Windows 11 gerekir.

| Bağlantı | Cihazlar | Gösterilen bilgi |
| --- | --- | --- |
| Bluetooth | Pil bilgisini Windows'a bildiren kulaklık, fare, klavye, kalem ve oyun kolları | Yüzde, bağlantı durumu |
| Logitech USB alıcısı (Unifying, Bolt, Lightspeed) | HID++ 2.0 ve üzerini kullanan cihazlar | Yüzde, şarj durumu, bağlantı durumu |
| ATK, MCHOSE, Razer USB alıcısı | Aşağıdaki listeye bakın | Yüzde, şarj durumu (cihaz bildiriyorsa), bağlantı durumu |
| Xbox Wireless Adapter | Xbox oyun kolları | Yaklaşık seviye, bağlantı durumu |

Alıcı ile bağlanan ATK, MCHOSE ve Razer cihazlarından desteklenenler:

| Marka | Cihazlar |
| --- | --- |
| ATK, VXE, VGN | `373B` ve `3554` kimlikli alıcı kullanan fareler (F1, A9, X1, MAD R, R1 serileri), ATK Zero, Z87 ve V75X klavyeler |
| MCHOSE fare | L7, M7, A7, K7, A5, G3, G7 serileri ve V3 modelleri |
| MCHOSE klavye | `41E4` alıcılı modeller (G87, G98 V2 vb.), G75 V2, G87 V2, K99 V3, G98 V3, K87 V3 |
| Razer kulaklık | BlackShark V2 HyperSpeed, V2 Pro (2023), V3, V3 Pro, V3 X; Barracuda Pro, Barracuda X (2022), X Chroma; Kraken V4 |

Bu destek, herkese açık protokol belgelerine göre yazılmıştır ve her modelde ayrı ayrı denenmemiştir. Cihazınız görünmüyorsa [tanılama raporu](#tanılama-raporu) ile bildirin.

Bilinen sınırlar:

- SteelSeries, Corsair, HyperX gibi diğer markaların 2,4 GHz alıcıları henüz desteklenmez. Razer farelerin ve BlackShark V2 Pro (2020) kulaklığın pili de okunmaz.
- HID++ 1.0 kullanan eski Logitech cihazları listelenmez.
- Bluetooth üzerinden şarj durumu okunmaz, yalnızca yüzde gösterilir.
- Bir Bluetooth cihazının yüzdesi Windows'un **Ayarlar > Bluetooth ve cihazlar** sayfasında görünmüyorsa Pulsium da gösteremez; cihaz yalnızca "Bağlı" olarak listelenir.

## Kurulum

### 1. Programı indirin

[Releases](https://github.com/xiorxd/pulsium/releases) sayfasındaki en son sürümden `pulsium.exe` dosyasını indirin.

Sayfada henüz sürüm yoksa programı [kaynaktan derleyebilirsiniz](#kaynaktan-derleme).

### 2. Kalıcı bir klasöre taşıyın

Dosyayı `C:\Users\<adınız>\Apps\Pulsium` gibi silinmeyecek bir klasöre koyun. Otomatik başlatma bu konumu kullanır.

### 3. Çalıştırın

`pulsium.exe` dosyasına çift tıklayın. Pencere açılmaz; saatin solunda cihazlarınızın göstergesi belirir. İlk tarama birkaç saniye sürebilir.

Dosya dijital olarak imzalı olmadığı için SmartScreen "Windows kişisel bilgisayarınızı korudu" uyarısı gösterebilir. Dosyayı bu deponun Releases sayfasından indirdiyseniz **Ek bilgi > Yine de çalıştır** ile devam edebilirsiniz. Önce doğrulamak isterseniz PowerShell'de aşağıdaki komutun sonucunu sürümdeki `pulsium.exe.sha256` dosyasıyla karşılaştırın:

```powershell
Get-FileHash .\pulsium.exe -Algorithm SHA256
```

### 4. İsteğe bağlı: bildirim alanı simgesini de sabitleyin

Gösterge kendiliğinden görünür, bu adım zorunlu değildir. Pulsium ayrıca bildirim alanına, tek bir cihazın yüzdesini gösteren küçük bir simge koyar. Windows yeni simgeleri varsayılan olarak `^` menüsüne gizler.

- **Windows 11:** Ayarlar > Kişiselleştirme > Görev çubuğu > Diğer sistem tepsisi simgeleri > Pulsium'u açın.
- **Windows 10:** Ayarlar > Kişiselleştirme > Görev çubuğu > Görev çubuğunda hangi simgelerin görüneceğini seçin > Pulsium'u açın.

Simgeyi `^` menüsünden görev çubuğuna sürüklemek de yeterlidir.

### 5. Windows ile başlatın

Göstergeye tıklayıp **Windows ile başlat** seçeneğini işaretleyin.

## Kullanım

### Görev çubuğu göstergesi

Her cihaz, türünü belirten bir simge (fare, klavye, kulaklık, oyun kolu) ve pil yüzdesiyle gösterilir.

| Görünüm | Anlamı |
| --- | --- |
| Beyaz (açık temada siyah) | Bağlı |
| Kırmızı | Pil %20 veya altında |
| Yeşil ve `+` | Şarj oluyor |
| Soluk | Uykuda veya kapalı; yanındaki yüzde bilinen son değerdir |
| `–` | Pil bilgisi yok |

En fazla sekiz cihaz gösterilir. Bağlı olmayan Bluetooth cihazları yalnızca menüde listelenir. Göstergeyi menüdeki **Görev çubuğunda göster** seçeneğiyle kapatabilirsiniz. Görev çubuğu açık pencerelerle tamamen dolarsa gösterge son düğmelerin üzerine gelebilir.

### Bildirim alanı simgesi

| Renk | Anlamı |
| --- | --- |
| Yeşil | Pil %50'nin üzerinde |
| Turuncu | Pil %21 – %50 arasında |
| Kırmızı | Pil %20 veya altında |
| Mavi | Cihaz şarj oluyor |
| Gri, `–` | Pil bilgisi olan bağlı cihaz yok |

Simge normalde bağlı cihazlar arasında **pili en düşük olanı** gösterir.

### Menü

Göstergeye veya simgeye tıklayın:

```text
  ATK F1 Ultimate         %85
  MCHOSE G75 Pro          %15
  Xbox Kontrolcüsü 1      ~%60
  Razer BlackShark V3     %60 (şarj oluyor)
  Galaxy Buds             Bağlı değil
  ───────────────────────────────
✓ En düşük pili göster
  Şimdi yenile
  ───────────────────────────────
  Düşük pil uyarısı               ▸
  Yenileme aralığı                ▸
✓ Görev çubuğunda göster
  Windows ile başlat
  ───────────────────────────────
  Tanılama raporu
  Çıkış
```

- **Belirli bir cihazı simgede göstermek için** listeden o cihaza tıklayın.
- **Otomatik seçime dönmek için** "En düşük pili göster" seçeneğine tıklayın.
- `~` işareti değerin yaklaşık olduğunu belirtir. Bu cihazlar kesin yüzde yerine seviye veya voltaj bildirir.
- USB alıcısı takılı olup yanıt vermeyen cihazlar "Uykuda veya kapalı" görünür. Cihazı kullanıp "Şimdi yenile"ye tıklamanız yeterlidir.

Menü, Windows'un dili Türkçeyse Türkçe, değilse İngilizce açılır.

### Bildirimler

Pil seçilen eşiğe düştüğünde cihaz başına bir bildirim gelir. Cihaz şarj olduktan veya eşiğin üzerine çıktıktan sonra yeniden uyarı verilebilir.

### Tanılama raporu

Menüdeki **Tanılama raporu**, birkaç saniye içinde bir metin dosyası oluşturup açar. Raporda takılı alıcıların model kimlikleri ve pil sorgularının ham yanıtları bulunur; seri numarası, tuş vuruşu veya kişisel dosya bulunmaz. Yeni bir cihaza destek eklemek için bu rapor yeterlidir.

### Komut satırı

Cihazları simge açmadan bir dosyaya yazdırabilirsiniz:

```powershell
Start-Process .\pulsium.exe -ArgumentList '--list' -RedirectStandardOutput cihazlar.txt -Wait
```

## Ayarlar

| Ayar | Seçenekler | Varsayılan |
| --- | --- | --- |
| Düşük pil uyarısı | Kapalı, %10, %20, %30 | %20 |
| Yenileme aralığı | 1, 5, 15, 30 dakika | 5 dakika |
| Görev çubuğunda göster | Açık, kapalı | Açık |
| Windows ile başlat | Açık, kapalı | Kapalı |

Ayarlar `HKEY_CURRENT_USER\Software\Pulsium` altında saklanır. Bilgisayara takılan alıcılar ve Bluetooth bağlantıları yenileme aralığını beklemeden, birkaç saniye içinde fark edilir. Alıcısı takılı bir cihazın açılıp kapanması ise bir sonraki yenilemede görünür. Razer kulaklıklara, bağlantıları etkilenmesin diye dakikada en fazla bir kez sorgu gönderilir.

## Kaynak tüketimi

- Program C ve doğrudan Windows API ile yazılmıştır; Electron, .NET veya tarayıcı bileşeni içermez.
- Boştayken tek bir iş parçacığı Windows'tan gelecek olayı bekler.
- Tarama, düşük öncelikli geçici bir iş parçacığında yapılır ve bitince kapanır.
- Yenileme zamanlayıcısı esnektir; Windows onu diğer işlerle birleştirerek işlemciyi ayrıca uyandırmaz.

GitHub Actions üzerindeki Windows makinesinde, kablosuz cihaz bağlı değilken ölçülen değerler:

| Ölçüm | Değer |
| --- | --- |
| Dosya boyutu | yaklaşık 90 KB |
| Özel bellek | 2,8 MB |
| Çalışma kümesi (paylaşılan Windows kitaplıkları dahil) | 14,1 MB |
| 20 saniye boştayken işlemci süresi | 0 ms |

Daha da az tüketim için yenileme aralığını 15 veya 30 dakika yapın.

## Sorun giderme

**Gösterge görünmüyor.** `^` menüsündeki Pulsium simgesine tıklayıp **Görev çubuğunda göster** seçeneğinin işaretli olduğundan emin olun. Program zaten çalışıyorsa ikinci kez açmak yeni simge oluşturmaz.

**Cihazım listede yok.** Cihazın [desteklenenler](#desteklenen-cihazlar) arasında olduğundan emin olun, cihazı uyandırın ve "Şimdi yenile"ye tıklayın.

**Bluetooth cihazım "Bağlı" görünüyor ama yüzde yok.** Yüzdenin Windows ayarlarında görünüp görünmediğini kontrol edin. Kulaklıklar yüzdeyi bağlantıdan birkaç saniye sonra bildirebilir. Yüzde yine gelmiyorsa cihazı Windows'tan kaldırıp yeniden eşleştirin.

**Yüzde, üreticinin uygulamasından farklı.** Bluetooth cihazları çoğunlukla %10'luk adımlarla bildirim yapar. Voltaj bildiren Logitech cihazlarında ise değer hesaplanır.

**Programı taşıdım, artık otomatik başlamıyor.** Yeni konumundan bir kez çalıştırın; kayıt kendiliğinden güncellenir.

Sorun sürüyorsa cihazı uyandırıp **Tanılama raporu** alın; raporu ve cihaz modelini ekleyerek bir [issue](https://github.com/xiorxd/pulsium/issues) açın.

## Kaldırma

1. Menüden **Windows ile başlat** işaretini kaldırın.
2. **Çıkış**'a tıklayın.
3. `pulsium.exe` dosyasını silin.
4. Ayarları da silmek için PowerShell'de şu komutu çalıştırın:

```powershell
Remove-Item HKCU:\Software\Pulsium
```

## Kaynaktan derleme

### Windows (MSYS2)

[MSYS2](https://www.msys2.org) kurun, **MSYS2 UCRT64** terminalini açın:

```bash
pacman -S --needed git make mingw-w64-ucrt-x86_64-gcc
```

```bash
git clone https://github.com/xiorxd/pulsium.git && cd pulsium
```

```bash
make CROSS=
```

### Linux (Debian, Ubuntu)

```bash
sudo apt install git make gcc gcc-mingw-w64-x86-64
```

```bash
git clone https://github.com/xiorxd/pulsium.git && cd pulsium
```

```bash
make
```

Çıktı `build/pulsium.exe` dosyasıdır. Testler `make test` ile çalışır.

### Yeni sürüm yayımlama

`v` ile başlayan bir etiket gönderildiğinde GitHub Actions programı derler ve Releases sayfasına ekler:

```bash
git tag v1.1.0 && git push origin v1.1.0
```

## Katkıda bulunma

| Dosya | Görevi |
| --- | --- |
| `src/main.c` | Simge, menü, bildirimler ve olaylar |
| `src/bluetooth.c` | Bluetooth cihazları |
| `src/widget.c` | Görev çubuğu göstergesi |
| `src/hid.c` | USB alıcılarını bulma ve okuma |
| `src/receivers.c`, `src/vendor.c` | ATK, MCHOSE ve Razer cihazları ile protokolleri |
| `src/report.c` | Tanılama raporu |
| `src/logitech.c`, `src/hidpp.c` | Logitech alıcıları ve HID++ protokolü |
| `src/xinput.c` | Xbox oyun kolları |
| `src/icon.c` | Simge çizimi |
| `src/text.c` | Türkçe ve İngilizce metinler |
| `src/settings.c` | Kayıtlı ayarlar |

Yeni bir model çoğu zaman `src/receivers.c` içindeki `matches` tablosuna bir satır eklemekle desteklenir. Yeni bir protokol için `src/vendor.c` dosyasına istek ve yanıt biçimini, `tests/test_vendor.c` dosyasına gerçek bir yanıt örneğini ekleyin. `make preview`, arayüzü örnek cihazlarla gösteren `build/preview.exe` dosyasını üretir. Göndermeden önce `make test` ve `make` komutlarının uyarısız bittiğini kontrol edin.

## Teşekkür

Protokol bilgileri şu projelerin belgelerinden derlenmiştir: [ATK_tray](https://github.com/Fan4Metal/ATK_tray), [atk-battery-tray](https://github.com/su1073033508-ops/atk-battery-tray), [ampere](https://github.com/crian/ampere), [mchose-battery-tray](https://github.com/marsuyone/mchose-battery-tray), [mchose-linux](https://github.com/alexfrih/mchose-linux), [HaloBattery](https://github.com/HeyOkay/HaloBattery), [myfinder-device-battery](https://github.com/wushuai0802/myfinder-device-battery), [OpenRazer](https://github.com/openrazer/openrazer), [blackshark-linux](https://github.com/everyoneexe/blackshark-linux), [barracuda-x-battery](https://github.com/nightdevx/barracuda-x-battery), [razer-blackshark-v2-hyperspeed-webhid](https://github.com/justik13/razer-blackshark-v2-hyperspeed-webhid).

## Lisans

[GNU AGPL v3.0](LICENSE)
