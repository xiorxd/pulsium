# Pulsium

[English](README.en.md)

Pulsium; kablosuz fare, klavye, kulaklık ve oyun kolunun pil seviyesini ve bağlantı durumunu Windows görev çubuğunda, saatin yanında gösterir.

![Simge durumları](docs/icons.png)

- Simgenin üzerinde doğrudan pil yüzdesi yazar.
- Fareyle üzerine gelince cihazların özeti, tıklayınca tüm cihazların listesi açılır.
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
| Xbox Wireless Adapter | Xbox oyun kolları | Yaklaşık seviye, bağlantı durumu |

Bilinen sınırlar:

- Razer, SteelSeries, Corsair, HyperX gibi markaların kendi 2,4 GHz USB alıcıları **desteklenmez**. Bu cihazlar pil bilgisini markaya özel protokollerle iletir. Aynı cihaz Bluetooth ile bağlanıyorsa görünebilir.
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

`pulsium.exe` dosyasına çift tıklayın. Pencere açılmaz, saatin yanında bir simge belirir.

Dosya dijital olarak imzalı olmadığı için SmartScreen "Windows kişisel bilgisayarınızı korudu" uyarısı gösterebilir. Dosyayı bu deponun Releases sayfasından indirdiyseniz **Ek bilgi > Yine de çalıştır** ile devam edebilirsiniz. Önce doğrulamak isterseniz PowerShell'de aşağıdaki komutun sonucunu sürümdeki `pulsium.exe.sha256` dosyasıyla karşılaştırın:

```powershell
Get-FileHash .\pulsium.exe -Algorithm SHA256
```

### 4. Simgeyi görev çubuğunda sabit tutun

Windows yeni simgeleri varsayılan olarak `^` menüsüne gizler.

- **Windows 11:** Ayarlar > Kişiselleştirme > Görev çubuğu > Diğer sistem tepsisi simgeleri > Pulsium'u açın.
- **Windows 10:** Ayarlar > Kişiselleştirme > Görev çubuğu > Görev çubuğunda hangi simgelerin görüneceğini seçin > Pulsium'u açın.

Simgeyi `^` menüsünden görev çubuğuna sürüklemek de yeterlidir.

### 5. Windows ile başlatın

Simgeye tıklayıp **Windows ile başlat** seçeneğini işaretleyin.

## Kullanım

### Simge

| Renk | Anlamı |
| --- | --- |
| Yeşil | Pil %50'nin üzerinde |
| Turuncu | Pil %21 – %50 arasında |
| Kırmızı | Pil %20 veya altında |
| Mavi | Cihaz şarj oluyor |
| Gri, `–` | Pil bilgisi olan bağlı cihaz yok |

Simge normalde bağlı cihazlar arasında **pili en düşük olanı** gösterir.

### Menü

Simgeye sol veya sağ tıklayın:

```text
  MX Master 3             %85
  Kulaklık                %15
  Xbox Kontrolcüsü 1      ~%60
  MX Keys                 %100 (şarj oluyor)
  Galaxy Buds             Bağlı değil
  ───────────────────────────────
✓ En düşük pili göster
  Şimdi yenile
  ───────────────────────────────
  Düşük pil uyarısı               ▸
  Yenileme aralığı                ▸
  Windows ile başlat
  ───────────────────────────────
  Çıkış
```

- **Belirli bir cihazı simgede göstermek için** listeden o cihaza tıklayın.
- **Otomatik seçime dönmek için** "En düşük pili göster" seçeneğine tıklayın.
- `~` işareti değerin yaklaşık olduğunu belirtir. Bu cihazlar kesin yüzde yerine seviye veya voltaj bildirir.
- Uykuya geçen veya kapatılan Logitech cihazları "Bağlı değil" görünür. Cihazı kullanıp "Şimdi yenile"ye tıklamanız yeterlidir.

Menü, Windows'un dili Türkçeyse Türkçe, değilse İngilizce açılır.

### Bildirimler

Pil seçilen eşiğe düştüğünde cihaz başına bir bildirim gelir. Cihaz şarj olduktan veya eşiğin üzerine çıktıktan sonra yeniden uyarı verilebilir.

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
| Windows ile başlat | Açık, kapalı | Kapalı |

Ayarlar `HKEY_CURRENT_USER\Software\Pulsium` altında saklanır. Bağlanan veya ayrılan cihazlar yenileme aralığını beklemeden, birkaç saniye içinde güncellenir.

## Kaynak tüketimi

- Program C ve doğrudan Windows API ile yazılmıştır; Electron, .NET veya tarayıcı bileşeni içermez.
- Boştayken tek bir iş parçacığı Windows'tan gelecek olayı bekler.
- Tarama, düşük öncelikli geçici bir iş parçacığında yapılır ve bitince kapanır.
- Yenileme zamanlayıcısı esnektir; Windows onu diğer işlerle birleştirerek işlemciyi ayrıca uyandırmaz.

GitHub Actions üzerindeki Windows makinesinde, kablosuz cihaz bağlı değilken ölçülen değerler:

| Ölçüm | Değer |
| --- | --- |
| Dosya boyutu | yaklaşık 95 KB |
| Özel bellek | 2,8 MB |
| Çalışma kümesi (paylaşılan Windows kitaplıkları dahil) | 13,9 MB |
| 20 saniye boştayken işlemci süresi | 0 ms |

Daha da az tüketim için yenileme aralığını 15 veya 30 dakika yapın.

## Sorun giderme

**Simge görünmüyor.** `^` menüsüne bakın ve [4. adımı](#4-simgeyi-görev-çubuğunda-sabit-tutun) uygulayın. Program zaten çalışıyorsa ikinci kez açmak yeni simge oluşturmaz.

**Cihazım listede yok.** Cihazın [desteklenenler](#desteklenen-cihazlar) arasında olduğundan emin olun, cihazı uyandırın ve "Şimdi yenile"ye tıklayın.

**Bluetooth cihazım "Bağlı" görünüyor ama yüzde yok.** Yüzdenin Windows ayarlarında görünüp görünmediğini kontrol edin. Kulaklıklar yüzdeyi bağlantıdan birkaç saniye sonra bildirebilir. Yüzde yine gelmiyorsa cihazı Windows'tan kaldırıp yeniden eşleştirin.

**Yüzde, üreticinin uygulamasından farklı.** Bluetooth cihazları çoğunlukla %10'luk adımlarla bildirim yapar. Voltaj bildiren Logitech cihazlarında ise değer hesaplanır.

**Programı taşıdım, artık otomatik başlamıyor.** Yeni konumundan bir kez çalıştırın; kayıt kendiliğinden güncellenir.

Sorun sürüyorsa `--list` çıktısını, cihaz modelini ve bağlantı türünü yazarak bir [issue](https://github.com/xiorxd/pulsium/issues) açın.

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
git tag v1.0.0 && git push origin v1.0.0
```

## Katkıda bulunma

| Dosya | Görevi |
| --- | --- |
| `src/main.c` | Simge, menü, bildirimler ve olaylar |
| `src/bluetooth.c` | Bluetooth cihazları |
| `src/logitech.c`, `src/hidpp.c` | Logitech alıcıları ve HID++ protokolü |
| `src/xinput.c` | Xbox oyun kolları |
| `src/icon.c` | Simge çizimi |
| `src/text.c` | Türkçe ve İngilizce metinler |
| `src/settings.c` | Kayıtlı ayarlar |

Yeni bir marka eklemek için `DeviceList` dolduran bir `scan_...` işlevi yazıp `src/scan.c` içinden çağırın. Göndermeden önce `make test` ve `make` komutlarının uyarısız bittiğini kontrol edin.

## Lisans

[GNU AGPL v3.0](LICENSE)
