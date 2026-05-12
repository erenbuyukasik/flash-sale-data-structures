# Flash Sale - Veri Yapıları Yönetim Sistemi ⚡

Bu proje, temel C++ veri yapıları algoritmalarını (Hash Map, Priority Queue, Graph, Stack vb.) değiştirmeden, modern bir web arayüzü ile yönetmenizi sağlayan tam entegre bir "C++ Engine Web Wrapper" sistemidir.

Projede C++ dosyası konsolda arka planda sürekli çalışırken, Python (Flask) sunucusu bu programı kontrol eder ve arayüz üzerinden gönderdiğiniz işlemleri (Ürün Ekleme, Kampanya Ekleme, Sipariş Kuyruğu vb.) saniyeler içerisinde C++'a ileterek web tarayıcınızda gösterir.

## 🛠️ Gereksinimler

Projeyi sorunsuz çalıştırabilmeniz için aşağıdaki gereksinimlerin bilgisayarınızda yüklü olması gerekir:

1. **Python 3.8+**: Sunucuyu çalıştırmak için gereklidir.
2. **Flask Kütüphanesi**: API ve sunucu bağlantıları için.
   ```bash
   pip install Flask
   ```
3. **C++ Derleyicisi (MinGW / g++)**: MSYS2 veya MinGW üzerinden kurulmuş olmalıdır. `flash_sale.exe` yeniden derlenmek istenirse bu gereklidir.

## 🚀 Projeyi Çalıştırma Adımları

Sistemi başlatmak son derece basittir. Python sunucusunu çalıştırdığınız anda C++ motoru da arka planda otomatik olarak ayağa kalkar.

1. **Terminali veya Komut İstemini (CMD / PowerShell) Açın.**
2. Projenin bulunduğu dizine gidin:
   ```bash
   cd "c:\Users\Eren\Veri Yapıları Proje"
   ```
3. **Python Sunucusunu Başlatın**:
   ```bash
   python app.py
   ```
4. Terminalinizde `* Running on http://127.0.0.1:5050` yazısını göreceksiniz.
5. **Web Tarayıcınızı Açın** ve şu adrese gidin:
   👉 **http://127.0.0.1:5050**

Her şey hazır! Karşınıza çıkan modern panelden tüm sistemi yönetebilirsiniz.

## 💡 Sistem Mimarisi & Özellikler

* **Kalıcı (Persistent) C++ Motoru**: Python, C++ dosyasını (`flash_sale.exe`) sadece bir kez açar ve arkada hep açık tutar. Bu sayede Sipariş Kuyrukları (VIP) ve Aktif Kampanyalar gibi sadece RAM'de tutulan veriler kaybolmaz.
* **Otomatik JSON Senkronizasyonu**: Arayüzden bir ürün sildiğinizde, fiyat güncellediğinizde veya stok azaldığında, C++ sistemi anında `products.json` dosyasını güncelleyerek web arayüzünün taze veri çekmesini sağlar.
* **Kampanya (Öncelik Kuyruğu) Mantığı**: Eklenen kampanyalar "Kalan Süreye" göre en acil olan ön planda olacak şekilde sıralanır. Kampanya eklendiği anda indirim uygulanır, "Bitir" butonuna basıldığında fiyat eski haline döner ve geçmişe aktarılır.
* **Gelişmiş Veri Yapıları Analizi**: `Performans Testi` menüsünden Vector, Hash Map, ve Heap gibi yapıların hız farklarını milisaniye (µs) cinsinden gerçek zamanlı olarak test edebilir ve C++'ın çıktılarını görebilirsiniz.

## 🛑 Sistemi Kapatmak

Projeyi durdurmak için `python app.py` komutunu çalıştırdığınız terminal penceresine gelip **`CTRL + C`** tuş kombinasyonuna basmanız yeterlidir. Bu işlem hem Python sunucusunu hem de arka plandaki C++ motorunu güvenli bir şekilde kapatacaktır.
