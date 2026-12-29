# Pulsium

[English](README.en.md)

Pulsium; kablosuz fare, klavye, kulaklık ve oyun kolunun pil seviyesini ve bağlantı durumunu Windows görev çubuğunda, saatin yanında gösterir.

![Görev çubuğundaki gösterge](docs/taskbar.png)

- Her cihazın simgesi ve pil yüzdesi doğrudan görev çubuğunda durur.
- Yanındaki yenileme düğmesiyle değerler tek tıkla güncellenir.
- Biçimi, boyutu, renkleri, cihaz sırası ve adları özelleştirilebilir.
- Pil azaldığında bir kez bildirim gönderir.
- Tek bir küçük `.exe` dosyasıdır. Kurulum, yönetici yetkisi ve ek çalışma zamanı gerektirmez.
- İnternete bağlanmaz, veri toplamaz.

## İçindekiler

- [Desteklenen cihazlar](#desteklenen-cihazlar)
- [Kurulum](#kurulum)
- [Kullanım](#kullanım)
- [Özelleştirme](#özelleştirme)
- [Ayarlar](#ayarlar)
- [Kaynak tüketimi](#kaynak-tüketimi)
- [Sorun giderme](#sorun-giderme)
- [Kaldırma](#kaldırma)
- [Kaynaktan derleme](#kaynaktan-derleme)
- [Katkıda bulunma](#katkıda-bulunma)
- [Lisans](#lisans)

## Desteklenen cihazlar

64 bit Windows 10 veya Windows 11 gerekir.

Bluetooth cihazlarında markanın önemi yoktur: pilini Windows'a bildiren her kulaklık, fare, klavye ve oyun kolu görünür. Kendi USB alıcısıyla bağlanan cihazlarda ise her marka farklı bir protokol kullanır; desteklenenler aşağıdadır.

### Fare ve klavye

| Marka | Cihazlar |
| --- | --- |
| Logitech | Unifying, Bolt ve Lightspeed alıcılı fare ve klavyeler |
| Razer | Pilini standart Razer protokolüyle bildiren kablosuz fare ve klavyeler (Viper, DeathAdder, Basilisk, Naga, Orochi, Cobra, BlackWidow, DeathStalker vb.) |
| SteelSeries | Aerox 3/5/9, Prime, Prime Mini, Rival 3 ve Rival 650 Wireless, Apex Pro TKL Wireless |
| Corsair | Dark Core, M65 Ultra, M75, Scimitar Elite, Harpoon, Ironclaw, Katar Pro Wireless, K57, K65 Plus |
| ASUS ROG / TUF | Gladius III, Keris, Harpe, Chakram, Spatha X, TUF M4; Azoth, Falchion, Strix Scope; ROG OMNI alıcısı |
| HyperX | Pulsefire Haste, Haste 2, Haste 2 S Wireless |
| ATK, VXE, VGN | Farelerin çoğu; Z87 ve V75X klavyeler |
| MCHOSE | L7, M7, A7, K7, A5, G3, G7 ve V3 fareler; G75 V2, G87, G98, K87 V3, K99 V3 klavyeler |
| Glorious | Model O, O-, D, D- Wireless, Model O 2, Model D 2 PRO |
| Pulsar, LAMZU, WLmouse, G-Wolves, VAXEE | Kablosuz farelerin çoğu |
| Attack Shark, Inphic, AJAZZ, Rapoo | X11, R1, X3, X6, R5; IN9; AJ159, AJ179; Rapoo VT serisi |
| Keychron, Cooler Master, MSI | M serisi 8K fareler; MM712, MM731; Clutch GM31, Versa 300 |
| AULA, Akko, MonsGeek, Epomaker, Redragon | CompX, Rongyuan ve Sonix alıcılı klavye ve farelerin bir bölümü |

### Kulaklık

| Marka | Cihazlar |
| --- | --- |
| Logitech | HID++ kullanan G serisi (G533, G733, G935, G PRO X vb.), G321, Astro A50 (5. nesil) |
| SteelSeries | Arctis 1, 7, 7+, 9; Nova 3, 5, 7, Pro, Elite; GameBuds |
| HyperX | Cloud II, II Core, III, III S, Alpha, Alpha 2, Flight, Stinger 2, Stinger Core Wireless |
| Corsair | Void, Void Pro, Void Elite, HS70, HS80, Virtuoso, Void v2 |
| Razer | BlackShark V2 HyperSpeed, V2 Pro (2023), V3, V3 Pro, V3 X; Barracuda Pro, X (2022), X Chroma; Kraken V4 |
| JBL | Quantum 350, 360, 520, 610, 650, 810, 850, 950 |
| Sony, Audeze, Jabra | INZONE H5, H9 II; Maxwell; Link 380 ve Link 390 alıcılı modeller |

### Oyun kolu

| Marka | Cihazlar |
| --- | --- |
| Xbox | Xbox Wireless Adapter (yaklaşık seviye) veya Bluetooth |
| PlayStation | DualSense, DualSense Edge, DualShock 4 (USB). Bluetooth'ta pil yalnızca Steam veya bir oyun tam raporu açtığında görünür |
| Nintendo | Switch Pro Controller, Joy-Con (Bluetooth) |
| 8BitDo, GameSir | Ultimate 2 ve D-input modundaki kollar; G7 Pro 8K, Nova, T3, Cyclone, N3S |

### Bilmeniz gerekenler

- Bu listelerin çoğu herkese açık protokol belgelerine göre yazıldı ve **her model gerçek cihazla tek tek denenmedi**. Görünmeyen veya yanlış değer gösteren bir model varsa [tanılama raporuyla](#tanılama-raporu) bildirin.
- Listede olmayan modeller, aynı alıcı yongasını kullanıyorsa yine de çalışabilir.
- `~` ile gösterilen değerler seviye veya voltajdan hesaplanır.
- Bazı cihazlar şarj durumunu bildirmez. Bluetooth üzerinden de yalnızca yüzde okunur.
- BlackShark V2 Pro (2020), Logitech G435, G535, G522 ve PRO X 2 kulaklıklar henüz desteklenmez.
- Bir Bluetooth cihazının yüzdesi Windows'un **Ayarlar > Bluetooth ve cihazlar** sayfasında görünmüyorsa Pulsium da genellikle gösteremez.

## Kurulum

### 1. Programı indirin

[Releases](https://github.com/xiorxd/pulsium/releases) sayfasındaki en son sürümden `pulsium.exe` dosyasını indirin.

Sayfada henüz sürüm yoksa programı [kaynaktan derleyebilirsiniz](#kaynaktan-derleme).

### 2. Kalıcı bir klasöre taşıyın

Dosyayı `C:\Users\<adınız>\Apps\Pulsium` gibi silinmeyecek bir klasöre koyun. Otomatik başlatma bu konumu kullanır.

### 3. Çalıştırın

`pulsium.exe` dosyasına çift tıklayın. Pulsium penceresi açılır, saatin solunda da cihazlarınızın göstergesi belirir. İlk tarama birkaç saniye sürebilir. Pencereyi kapatabilirsiniz; Pulsium arka planda çalışmaya devam eder.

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

Pulsium penceresinin **Genel** bölümünden **Windows ile başlat** seçeneğini açın. Bilgisayar açılırken pencere gösterilmez, program doğrudan arka planda başlar.

## Kullanım

### Görev çubuğu göstergesi

Her cihaz, türünü belirten bir simge (fare, klavye, kulaklık, oyun kolu) ve pil yüzdesiyle gösterilir.

| Görünüm | Anlamı |
| --- | --- |
| Beyaz (açık temada siyah) | Bağlı |
| Kırmızı | Pil azaldı (varsayılan sınır %20) |
| Yeşil ve şimşek | Şarj oluyor |
| Soluk | Uykuda veya kapalı; yanındaki yüzde bilinen son değerdir |
| `–` | Pil bilgisi yok |

En sağdaki **yenileme düğmesi** cihazları hemen yeniden okur; okuma sürerken soluklaşır. Düğmeyi **İçerik** bölümünden gizleyebilirsiniz.

En fazla sekiz cihaz gösterilir. Bağlı olmayan Bluetooth cihazları yalnızca menüde listelenir. Göstergeyi **İçerik** bölümündeki **Görev çubuğunda göster** seçeneğiyle kapatabilirsiniz. Windows 10'da pencere düğmeleri göstergeye yer açacak şekilde daraltılır; Windows 11'de görev çubuğu tamamen dolarsa gösterge son düğmelerin üzerine gelebilir.

### Bildirim alanı simgesi

| Renk | Anlamı |
| --- | --- |
| Yeşil | Pil %50'nin üzerinde |
| Turuncu | Pil %21 – %50 arasında |
| Kırmızı | Pil %20 veya altında |
| Mavi | Cihaz şarj oluyor |
| Gri, `–` | Pil bilgisi olan bağlı cihaz yok |

Simge normalde bağlı cihazlar arasında **pili en düşük olanı** gösterir.

### Pencere ve menü

Bütün ayarlar Pulsium penceresindedir. Pencereyi açmak için `^` menüsündeki Pulsium simgesine tıklayın veya `pulsium.exe` dosyasını yeniden çalıştırın.

Göstergeye tıklamak hiçbir şey açmaz; yalnızca sağındaki yenileme düğmesi çalışır. Simgeye sağ tıklayınca kısa bir menü gelir:

```text
  ATK X1 Ultimate 2.0     %95
  Razer BlackShark V2 Pro %78
  ───────────────────────────────
  Pulsium'u aç
  Şimdi yenile
  ───────────────────────────────
  Çıkış
```

- Üstteki cihazlar yalnızca bilgi içindir.
- **Çıkış** programı ve açıksa penceresini tamamen kapatır.
- Aynı menünün göstergeye sağ tıklayınca da açılmasını isterseniz **Genel > Çubuğa sağ tıklayınca menüyü aç** seçeneğini açın.
- Saatin yanındaki simge normalde pili en düşük cihazı gösterir. Belirli bir cihazı göstermek için **Cihazlar** bölümünde cihazı seçip **Saatin yanındaki simge > Bu cihaz** deyin.
- `~` işareti değerin yaklaşık olduğunu belirtir. Bu cihazlar kesin yüzde yerine seviye veya voltaj bildirir.
- USB alıcısı takılı olup yanıt vermeyen cihazlar "Uykuda veya kapalı" görünür. Cihazı uyandırıp yenileme düğmesine tıklayın veya kısa bir süre bekleyin. Uyuyan cihazın adı ve bilinen son yüzdesi, bilgisayar yeniden başlasa da korunur.

Program, Windows'un dili Türkçeyse Türkçe, değilse İngilizce açılır. Dili **Genel** bölümünden sabitleyebilirsiniz.

### Bildirimler

Pil seçilen eşiğe düştüğünde cihaz başına bir bildirim gelir. Cihaz şarj olduktan veya eşiğin üzerine çıktıktan sonra yeniden uyarı verilebilir.

### Tanılama raporu

**Genel** bölümündeki **Tanılama raporu**, birkaç saniye içinde bir metin dosyası oluşturup açar. Raporda takılı alıcıların model kimlikleri ve pil sorgularının ham yanıtları bulunur; seri numarası, tuş vuruşu veya kişisel dosya bulunmaz. Yeni bir cihaza destek eklemek için bu rapor yeterlidir.

### Komut satırı

Cihazları simge açmadan bir dosyaya yazdırabilirsiniz:

```powershell
Start-Process .\pulsium.exe -ArgumentList '--list' -RedirectStandardOutput cihazlar.txt -Wait
```

## Özelleştirme

Özelleştirme, Pulsium penceresinin bölümlerinden yapılır.

![Pulsium penceresi](docs/customize.png)

Her değişiklik üstteki önizlemede ve görev çubuğunda anında görünür, kendiliğinden kaydedilir. Pencere Windows'un açık veya koyu temasına uyar ve klavyeyle de kullanılabilir.

| Bölüm | Neler değişir |
| --- | --- |
| Görünüm | Biçim (yüzde, pil, halka, yalnız yazı, yalnız simge), simge ve yazı boyutu, yazı kalınlığı, cihazlar arası boşluk, saate uzaklık, arka plan ile yoğunluğu ve köşeleri |
| İçerik | Cihaz adları, adın yeri ve uzunluğu, yüzde işareti, şarj işareti, ayırıcı çizgiler, yenileme düğmesi, uykudaki cihazların gizlenmesi veya soluklaştırılması |
| Renkler | Sade veya pil seviyesine göre renk düzeni, rengin nereye uygulanacağı, altı ayrı renk, düşük ve orta pil sınırları |
| Cihazlar | Cihazı gizleme, yeniden adlandırma, simgesini ve sırasını değiştirme. Adı boş bırakmak özgün adı geri getirir. Saatin yanındaki simgede hangi cihazın görüneceği de buradan seçilir |
| Genel | Otomatik başlatma, sağ tıklama menüsü, pil uyarıları, yenileme aralığı, dil, tanılama raporu, görünümü sıfırlama, programı kapatma |

![Cihazlar bölümü](docs/devices.png)

Renk seçmediğiniz sürece renkler Windows temasına uyar. Görev çubuğunda yer kalmazsa cihaz adları önce kısaltılır, sonra gizlenir.

Pencere ayrı bir süreçte çalışır. Kapattığınızda kullandığı bellek tamamen geri verilir.

### Cihaz adları

Pulsium önce cihazın gerçek modelini öğrenmeye çalışır:

- **Bluetooth ve Logitech:** adı cihazın kendisi bildirir.
- **ATK, VXE, VGN, Pulsar, LAMZU, MCHOSE, Corsair:** alıcıya bağlı farenin model numarası sorulur ve bilinen modellerin listesinden adı bulunur. Böylece `Wireless mouse 8k dongle-L` yerine farenin adı görünür.
- **Diğerleri:** alıcının bildirdiği ad kullanılır.

Listede olmayan bir model "ATK Fare" gibi genel bir adla görünür; **Cihazlar** bölümünden istediğiniz adı verebilirsiniz.

## Ayarlar

| Ayar | Seçenekler | Varsayılan |
| --- | --- | --- |
| Düşük pil uyarısı | Kapalı, %10, %20, %30 | %20 |
| Yenileme aralığı | 1, 5, 15, 30 dakika | 5 dakika |
| Görev çubuğunda göster | Açık, kapalı | Açık |
| Windows ile başlat | Açık, kapalı | Kapalı |
| Şarj dolunca bildir | Açık, kapalı | Kapalı |
| Çubuğa sağ tıklayınca menüyü aç | Açık, kapalı | Kapalı |
| Dil | Otomatik, Türkçe, English | Otomatik |

Ayarlar `HKEY_CURRENT_USER\Software\Pulsium` altında saklanır. Bilgisayara takılan alıcılar ve Bluetooth bağlantıları yenileme aralığını beklemeden, birkaç saniye içinde fark edilir. Uyuyan veya kapalı bir cihaz varken Pulsium, siz bilgisayarı kullandığınız sürece yaklaşık 20 saniyede bir yalnızca o cihazı yoklar; uyanan cihaz böylece kısa sürede görünür. Kulaklıklar, bağlantıları etkilenmesin diye kendiliğinden daha seyrek (yaklaşık 40-60 saniyede bir) sorulur; yenileme düğmesi ise bu beklemeyi atlar. Uyanık cihazlara bu yoklamada sorgu gönderilmez, pilleri harcanmaz.

## Kaynak tüketimi

- Program C ve doğrudan Windows API ile yazılmıştır; Electron, .NET veya tarayıcı bileşeni içermez.
- Boştayken tek bir iş parçacığı Windows'tan gelecek olayı bekler.
- Tarama, düşük öncelikli geçici bir iş parçacığında yapılır ve bitince kapanır.
- Yenileme zamanlayıcısı esnektir; Windows onu diğer işlerle birleştirerek işlemciyi ayrıca uyandırmaz.

GitHub Actions üzerindeki Windows makinesinde, kablosuz cihaz bağlı değilken ölçülen değerler:

| Ölçüm | Değer |
| --- | --- |
| Dosya boyutu | yaklaşık 290 KB |
| Özel bellek | 2,8 MB |
| Çalışma kümesi (paylaşılan Windows kitaplıkları dahil) | 14,1 MB |
| 20 saniye boştayken işlemci süresi | 0 ms |

Daha da az tüketim için yenileme aralığını 15 veya 30 dakika yapın.

## Sorun giderme

**Gösterge görünmüyor.** `pulsium.exe` dosyasını yeniden açın ve **İçerik > Görev çubuğunda göster** seçeneğinin açık olduğundan emin olun.

**SmartScreen uyarısı çıkıyor.** Windows, dijital imzası veya yeterli indirme geçmişi olmayan her yeni programda bu uyarıyı gösterir; zararlı yazılım bulunduğu anlamına gelmez. Dosyayı yalnızca bu deponun Releases sayfasından indirin, [doğrulama kodunu](#3-çalıştırın) karşılaştırın, sonra **Ek bilgi > Yine de çalıştır** deyin. Programı kendiniz [derlerseniz](#kaynaktan-derleme) uyarı çıkmaz.

**Cihazım listede yok.** Cihazın [desteklenenler](#desteklenen-cihazlar) arasında olduğundan emin olun, cihazı uyandırın ve yenileme düğmesine tıklayın.

**Bluetooth cihazım "Bağlı" görünüyor ama yüzde yok.** Yüzdenin Windows ayarlarında görünüp görünmediğini kontrol edin. Kulaklıklar yüzdeyi bağlantıdan birkaç saniye sonra bildirebilir. Yüzde yine gelmiyorsa cihazı Windows'tan kaldırıp yeniden eşleştirin.

**Yüzde, üreticinin uygulamasından farklı.** Bluetooth cihazları çoğunlukla %10'luk adımlarla bildirim yapar. Voltaj bildiren Logitech cihazlarında ise değer hesaplanır.

**Programı taşıdım, artık otomatik başlamıyor.** Yeni konumundan bir kez çalıştırın; kayıt kendiliğinden güncellenir.

Sorun sürüyorsa cihazı uyandırıp **Tanılama raporu** alın; raporu ve cihaz modelini ekleyerek bir [issue](https://github.com/xiorxd/pulsium/issues) açın.

## Kaldırma

1. **Genel** bölümünden **Windows ile başlat** seçeneğini kapatın.
2. Aynı bölümün altındaki **Çıkış**'a tıklayın.
3. `pulsium.exe` dosyasını silin.
4. Ayarları da silmek için PowerShell'de şu komutu çalıştırın:

```powershell
Remove-Item HKCU:\Software\Pulsium -Recurse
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
git tag v1.3.0 && git push origin v1.3.0
```

## Katkıda bulunma

| Dosya | Görevi |
| --- | --- |
| `src/main.c` | Simge, menü, bildirimler ve olaylar |
| `src/bluetooth.c` | Bluetooth cihazları |
| `src/widget.c` | Görev çubuğu göstergesi |
| `src/bar.c`, `src/paint.c` | Göstergenin yerleşimi ve çizimi |
| `src/customize.c` | Pulsium penceresi |
| `src/names.c` | Bilinen modellerin adları |
| `src/hid.c` | USB alıcılarını bulma ve okuma |
| `src/models.c` | Desteklenen cihazların listesi |
| `src/probes.c`, `src/probe.c` | Cihaz ailelerinin istek ve yanıt tanımları |
| `src/vendor.c` | Tabloya sığmayan ATK, MCHOSE ve Razer protokolleri |
| `src/receivers.c` | USB alıcılarına sorgu gönderme |
| `src/report.c` | Tanılama raporu |
| `src/logitech.c`, `src/hidpp.c` | Logitech alıcıları ve HID++ protokolü |
| `src/xinput.c` | Xbox oyun kolları |
| `src/icon.c` | Simge çizimi |
| `src/text.c` | Türkçe ve İngilizce metinler |
| `src/settings.c` | Kayıtlı ayarlar |

Yeni bir model çoğu zaman `src/models.c` tablosuna ürün kimliğini eklemekle desteklenir. Yeni bir protokol için `src/probes.c` dosyasına isteği, yanıtın nasıl tanınacağını ve yüzdenin hangi baytta olduğunu, `tests/test_probe.c` dosyasına da gerçek bir yanıt örneğini ekleyin. `make sleep-test`, cihazların uyuyup uyanmasını sınayan ve Windows'ta çalışan `build/test_sleep.exe` dosyasını üretir. `make preview`, arayüzü örnek cihazlarla gösteren `build/preview.exe` dosyasını üretir. Göndermeden önce `make test` ve `make` komutlarının uyarısız bittiğini kontrol edin.

## Teşekkür

Protokol bilgileri şu projelerin belgelerinden derlenmiştir: [ATK_tray](https://github.com/Fan4Metal/ATK_tray), [atk-battery-tray](https://github.com/su1073033508-ops/atk-battery-tray), [ampere](https://github.com/crian/ampere), [mchose-battery-tray](https://github.com/marsuyone/mchose-battery-tray), [mchose-linux](https://github.com/alexfrih/mchose-linux), [HaloBattery](https://github.com/HeyOkay/HaloBattery), [myfinder-device-battery](https://github.com/wushuai0802/myfinder-device-battery), [HeadsetControl](https://github.com/Sapd/HeadsetControl), [mouse-protocol](https://github.com/OpenMouse-Project/mouse-protocol), [rivalcfg](https://github.com/flozz/rivalcfg), [OpenRazer](https://github.com/openrazer/openrazer), [blackshark-linux](https://github.com/everyoneexe/blackshark-linux), [barracuda-x-battery](https://github.com/nightdevx/barracuda-x-battery), [razer-blackshark-v2-hyperspeed-webhid](https://github.com/justik13/razer-blackshark-v2-hyperspeed-webhid).

## Lisans

[GNU AGPL v3.0](LICENSE)
