#include <iostream>
#include <unordered_map>
#include <map>
#include <queue>
#include <stack>
#include <list>
#include <vector>
#include <string>
#include <chrono>
#include <cstdlib>
#include <algorithm>
#include <set>
#include <fstream>

using namespace std;

// ürün bilgilerini tutan yapı
struct Product {
    int id;
    string name;
    string category;
    double price;
    int stock;
};

// kampanya bilgilerini tutan yapı
// operator< tanımladık çünkü priority_queue'da kullanacağız
// en kısa süre kalan kampanya üste gelsin diye ters sıralama yaptık
struct Campaign {
    int id;
    int productId;
    double discountRate;
    int remainingTime; // dakika cinsinden
    double oldPrice; // indirim oncesi fiyat

    bool operator<(const Campaign& other) const {
        return remainingTime > other.remainingTime; // küçük süre = yüksek öncelik
    }
};

// sipariş yapısı - VIP ve normal siparişler ayrı kuyruklarda işleniyor
struct Order {
    int id;
    int customerId;
    int productId;
    bool isVip;
    int priority;

    bool operator<(const Order& other) const {
        return priority < other.priority; // yüksek öncelik puanı = önce işlenir
    }
};

// admin işlemlerini undo için saklıyoruz
struct AdminAction {
    string actionType;
    int productId;
    double oldPrice;
};

// --- global veri yapıları ---

// id'ye göre hızlı erişim için hash map
unordered_map<int, Product> productMap;

// fiyata göre sıralı erişim için balanced BST (std::map)
map<double, vector<int>> priceMap;

// duplicate id kontrolü için
set<int> productIdSet;

// ürün öneri sistemi için adjacency list şeklinde graf
unordered_map<int, vector<int>> productGraph;

// en acil kampanyayı bulmak için max-heap (ama ters karşılaştırma ile min-heap gibi çalışıyor)
priority_queue<Campaign> campaignQueue;

// normal siparişler FIFO sırasıyla işleniyor
queue<Order> normalOrders;

// VIP siparişler öncelik sırasına göre işleniyor
priority_queue<Order> vipOrders;

// fiyat güncellemelerini geri almak için yığın
stack<AdminAction> undoStack;

// biten kampanyaların geçmişi için çift yönlü bağlı liste
list<Campaign> campaignHistory;

void saveProductsToJson();

// yeni ürün ekle
void addProduct() {
    Product p;

    cout << "Urun ID: ";
    cin >> p.id;

    // aynı id'den ikinci ürün eklenemesin
    if (productIdSet.find(p.id) != productIdSet.end()) {
        cout << "Bu ID'ye sahip bir urun zaten var. Tekrar eklenemez.\n";
        return;
    }

    cout << "Urun adi: ";
    cin >> p.name;

    cout << "Kategori: ";
    cin >> p.category;

    cout << "Fiyat: ";
    cin >> p.price;

    cout << "Stok: ";
    cin >> p.stock;

    // üç yapıya birden ekliyoruz: hash map, fiyat map'i, id seti
    productMap[p.id] = p;
    priceMap[p.price].push_back(p.id);
    productIdSet.insert(p.id);

    cout << "Urun basariyla eklendi.\n";
    saveProductsToJson();
}

// id'ye göre ürün ara - O(1) ortalama
void findProduct() {
    int id;
    cout << "Aranacak urun ID: ";
    cin >> id;

    if (productMap.find(id) != productMap.end()) {
        Product p = productMap[id];

        cout << "\nUrun bulundu:\n";
        cout << "ID: " << p.id << endl;
        cout << "Ad: " << p.name << endl;
        cout << "Kategori: " << p.category << endl;
        cout << "Fiyat: " << p.price << endl;
        cout << "Stok: " << p.stock << endl;
    } else {
        cout << "Urun bulunamadi.\n";
    }
}

// ürünü tüm yapılardan temizle
void deleteProduct() {
    int id;
    cout << "Silinecek urun ID: ";
    cin >> id;

    if (productMap.find(id) == productMap.end()) {
        cout << "Urun bulunamadi.\n";
        return;
    }

    double price = productMap[id].price;
    productMap.erase(id);
    productIdSet.erase(id);

    // fiyat map'inden de çıkar, vektör boşaldıysa o anahtarı da sil
    auto& v = priceMap[price];
    v.erase(remove(v.begin(), v.end(), id), v.end());
    if (v.empty()) {
        priceMap.erase(price);
    }

    // graftan da temizle: hem düğümü hem de diğer düğümlerdeki referansları sil
    productGraph.erase(id);
    for (auto& pair : productGraph) {
        auto& list = pair.second;
        list.erase(remove(list.begin(), list.end(), id), list.end());
    }

    cout << "Urun basariyla silindi.\n";
    saveProductsToJson();
}

// fiyat aralığındaki ürünleri listele
// map sıralı tuttuğu için lower_bound ile direkt başlangıca atlanıyor - O(log n + k)
void listProductsByPriceRange() {
    double minPrice, maxPrice;

    cout << "Minimum fiyat: ";
    cin >> minPrice;

    cout << "Maximum fiyat: ";
    cin >> maxPrice;

    cout << "\nFiyat araligindaki urunler:\n";

    for (auto it = priceMap.lower_bound(minPrice); it != priceMap.end() && it->first <= maxPrice; ++it) {
        for (int id : it->second) {
            Product p = productMap[id];
            cout << "ID: " << p.id << " | " << p.name << " | Fiyat: " << p.price << endl;
        }
    }
}

// kampanya ekle ve ürünün fiyatını hemen güncelle
void addCampaign() {
    Campaign c;

    cout << "Kampanya ID: ";
    cin >> c.id;

    cout << "Urun ID: ";
    cin >> c.productId;

    if (productMap.find(c.productId) == productMap.end()) {
        cout << "Bu ID'ye ait urun yok.\n";
        return;
    }

    cout << "Indirim orani: ";
    cin >> c.discountRate;

    cout << "Kalan sure dakika: ";
    cin >> c.remainingTime;

    // eski fiyatı sakla, yeni fiyatı hesapla
    Product& p = productMap[c.productId];
    c.oldPrice = p.price;
    double newPrice = p.price * (1.0 - (c.discountRate / 100.0));

    // fiyat map'ini güncelle: eski fiyattan çıkar, yeni fiyata ekle
    auto& oldList = priceMap[c.oldPrice];
    oldList.erase(remove(oldList.begin(), oldList.end(), c.productId), oldList.end());
    if (oldList.empty()) {
        priceMap.erase(c.oldPrice);
    }

    p.price = newPrice;
    priceMap[newPrice].push_back(c.productId);

    // priority queue en kısa süreliyi otomatik üste taşıyor
    campaignQueue.push(c);

    cout << "Kampanya eklendi.\n";
    saveProductsToJson();
}

// heap'in tepesindeki = en kısa süreli kampanyayı göster - O(1)
void showUrgentCampaign() {
    if (campaignQueue.empty()) {
        cout << "Aktif kampanya yok.\n";
        return;
    }

    Campaign c = campaignQueue.top();

    cout << "\nEn yakin bitecek kampanya:\n";
    cout << "Kampanya ID: " << c.id << endl;
    cout << "Urun ID: " << c.productId << endl;
    cout << "Indirim: %" << c.discountRate << endl;
    cout << "Kalan sure: " << c.remainingTime << " dakika\n";
}

// en acil kampanyayı bitir: heap'ten çıkar, fiyatı eski haline getir
void finishUrgentCampaign() {
    if (campaignQueue.empty()) {
        cout << "Aktif kampanya yok.\n";
        return;
    }

    Campaign c = campaignQueue.top();
    campaignQueue.pop();

    // geçmiş kampanyalara ekle
    campaignHistory.push_back(c);

    // ürün hâlâ varsa fiyatını kampanya öncesine döndür
    if (productMap.find(c.productId) != productMap.end()) {
        Product& p = productMap[c.productId];
        double currentPrice = p.price;

        auto& currList = priceMap[currentPrice];
        currList.erase(remove(currList.begin(), currList.end(), c.productId), currList.end());
        if (currList.empty()) {
            priceMap.erase(currentPrice);
        }

        p.price = c.oldPrice;
        priceMap[c.oldPrice].push_back(c.productId);
        saveProductsToJson();
    }

    cout << "Kampanya tamamlandi ve gecmise eklendi.\n";
}

// sipariş ekle: VIP ise priority_queue'ya, değilse normal queue'ya
void addOrder() {
    Order o;

    cout << "Siparis ID: ";
    cin >> o.id;

    cout << "Musteri ID: ";
    cin >> o.customerId;

    cout << "Urun ID: ";
    cin >> o.productId;

    if (productMap.find(o.productId) == productMap.end()) {
        cout << "Bu urun bulunamadi.\n";
        return;
    }

    cout << "VIP mi? 1=Evet, 0=Hayir: ";
    cin >> o.isVip;

    if (o.isVip) {
        cout << "VIP oncelik puani: ";
        cin >> o.priority;
        vipOrders.push(o); // max-heap, en yüksek öncelik önce çıkar
    } else {
        o.priority = 0;
        normalOrders.push(o); // FIFO queue
    }

    cout << "Siparis eklendi.\n";
}

// sipariş işle: VIP her zaman normalden önce gelir
void processOrder() {

    if (!vipOrders.empty()) {
        // VIP kuyruğundan en yüksek öncelikliyi al
        Order o = vipOrders.top();
        vipOrders.pop();

        if (productMap[o.productId].stock > 0) {
            productMap[o.productId].stock--;
            cout << "VIP siparis islendi. Siparis ID: " << o.id << endl;
            cout << "Kalan stok: " << productMap[o.productId].stock << endl;
        } else {
            cout << "Stok yetersiz. VIP siparis islenemedi.\n";
        }

    } else if (!normalOrders.empty()) {
        // normal kuyruktan FIFO sırasıyla al
        Order o = normalOrders.front();
        normalOrders.pop();

        if (productMap[o.productId].stock > 0) {
            productMap[o.productId].stock--;
            cout << "Normal siparis islendi. Siparis ID: " << o.id << endl;
            cout << "Kalan stok: " << productMap[o.productId].stock << endl;
        } else {
            cout << "Stok yetersiz. Siparis islenemedi.\n";
        }

    } else {
        cout << "Bekleyen siparis yok.\n";
    }

    saveProductsToJson();
}

// fiyat güncelle + işlemi undo stack'e kaydet
void updateProductPrice() {
    int id;
    double newPrice;

    cout << "Fiyati degisecek urun ID: ";
    cin >> id;

    if (productMap.find(id) == productMap.end()) {
        cout << "Urun bulunamadi.\n";
        return;
    }

    Product& p = productMap[id];
    double oldPrice = p.price;

    // geri alma için eski değeri stack'e push'la
    AdminAction action;
    action.actionType = "PRICE_UPDATE";
    action.productId = id;
    action.oldPrice = oldPrice;
    undoStack.push(action);

    cout << "Yeni fiyat: ";
    cin >> newPrice;

    // fiyat map'inden eski kaydı sil
    auto& oldList = priceMap[oldPrice];
    for (auto it = oldList.begin(); it != oldList.end(); ++it) {
        if (*it == id) {
            oldList.erase(it);
            break;
        }
    }
    if (oldList.empty()) {
        priceMap.erase(oldPrice);
    }

    // yeni fiyatla güncelle
    p.price = newPrice;
    priceMap[newPrice].push_back(id);

    cout << "Fiyat guncellendi.\n";
    saveProductsToJson();
}

// son admin işlemini geri al (şimdilik sadece fiyat güncellemesi destekleniyor)
void undoLastAction() {
    if (undoStack.empty()) {
        cout << "Geri alinacak islem yok.\n";
        return;
    }

    AdminAction action = undoStack.top();
    undoStack.pop();

    if (action.actionType == "PRICE_UPDATE") {
        productMap[action.productId].price = action.oldPrice;
        cout << "Son fiyat guncellemesi geri alindi.\n";
        saveProductsToJson();
    }
}

// ürünler arası "birlikte alınan" ilişkisi ekle (yönlü kenar)
void addProductRelation() {
    int mainProductId, relatedProductId;

    cout << "Ana urun ID: ";
    cin >> mainProductId;

    cout << "Iliskili urun ID: ";
    cin >> relatedProductId;

    if (productMap.find(mainProductId) == productMap.end() ||
        productMap.find(relatedProductId) == productMap.end()) {
        cout << "Urunlerden biri bulunamadi. Iliski eklenemedi.\n";
        return;
    }

    productGraph[mainProductId].push_back(relatedProductId);

    cout << "Urun iliskisi eklendi.\n";
}

// verilen ürünle birlikte önerilen ürünleri göster (graf'taki komşular)
void showRelatedProducts() {
    int productId;

    cout << "Oneri alinacak urun ID: ";
    cin >> productId;

    if (productMap.find(productId) == productMap.end()) {
        cout << "Urun bulunamadi.\n";
        return;
    }

    if (productGraph.find(productId) == productGraph.end() ||
        productGraph[productId].empty()) {
        cout << "Bu urun icin onerilen urun yok.\n";
        return;
    }

    cout << "\nBu urunle birlikte onerilen urunler:\n";

    for (int relatedId : productGraph[productId]) {
        Product p = productMap[relatedId];
        cout << "ID: " << p.id
             << " | Ad: " << p.name
             << " | Kategori: " << p.category
             << " | Fiyat: " << p.price
             << endl;
    }
}

// --- JSON yardımcı fonksiyonları ---
// elle yazılmış basit parser, harici kütüphane kullanmak istemedik

// string değer çek: "key":"value" formatından
string getJsonStringValue(string line, string key) {
    string searchKey = "\"" + key + "\":\"";
    int start = line.find(searchKey);

    if (start == string::npos) {
        return "";
    }

    start += searchKey.length();
    int end = line.find("\"", start);

    return line.substr(start, end - start);
}

// int değer çek: "key":123 formatından
int getJsonIntValue(string line, string key) {
    string searchKey = "\"" + key + "\":";
    int start = line.find(searchKey);

    if (start == string::npos) {
        return 0;
    }

    start += searchKey.length();
    int end = line.find(",", start);

    if (end == string::npos) {
        end = line.find("}", start);
    }

    return stoi(line.substr(start, end - start));
}

// double değer çek: "key":1.23 formatından
double getJsonDoubleValue(string line, string key) {
    string searchKey = "\"" + key + "\":";
    int start = line.find(searchKey);

    if (start == string::npos) {
        return 0;
    }

    start += searchKey.length();
    int end = line.find(",", start);

    if (end == string::npos) {
        end = line.find("}", start);
    }

    return stod(line.substr(start, end - start));
}

// tüm ürünleri products.json'a yaz (her değişiklikte çağrılıyor)
void saveProductsToJson() {
    ofstream file("products.json");

    file << "[\n";

    int counter = 0;

    for (auto item : productMap) {
        Product p = item.second;

        file << "  {";
        file << "\"id\":" << p.id << ",";
        file << "\"name\":\"" << p.name << "\",";
        file << "\"category\":\"" << p.category << "\",";
        file << "\"price\":" << p.price << ",";
        file << "\"stock\":" << p.stock;
        file << "}";

        counter++;

        if (counter < productMap.size()) {
            file << ",";
        }

        file << "\n";
    }

    file << "]\n";

    file.close();

    cout << "Urunler products.json dosyasina kaydedildi.\n";
}

// program başlarken products.json varsa yükle
void loadProductsFromJson() {
    ifstream file("products.json");

    if (!file.is_open()) {
        return; // dosya yoksa boş başla, sorun değil
    }

    string line;

    while (getline(file, line)) {
        // her satır bir ürün objesi, id alanı varsa parse et
        if (line.find("\"id\"") != string::npos) {
            Product p;

            p.id = getJsonIntValue(line, "id");
            p.name = getJsonStringValue(line, "name");
            p.category = getJsonStringValue(line, "category");
            p.price = getJsonDoubleValue(line, "price");
            p.stock = getJsonIntValue(line, "stock");

            productMap[p.id] = p;
            priceMap[p.price].push_back(p.id);
            productIdSet.insert(p.id);
        }
    }

    file.close();

    cout << "Kayitli urunler products.json dosyasindan yuklendi.\n";
}

// geçmiş listesindeki tüm kampanyaları göster
void showCampaignHistory() {

    if (campaignHistory.empty()) {
        cout << "Kampanya gecmisi bos.\n";
        return;
    }

    cout << "\nKampanya gecmisi:\n";

    for (Campaign c : campaignHistory) {
        cout << "Kampanya ID: " << c.id
             << " | Urun ID: " << c.productId
             << " | Indirim: %" << c.discountRate
             << endl;
    }
}

// --- performans testleri ---
// aynı işi farklı veri yapılarıyla yapıp süreyi karşılaştırıyoruz

// unordered_map vs vector: arama hızı karşılaştırması
// vectorde arama daha uzun sürüyor, hashmapte daha hızlı bulunuyor
void performanceTestHashMapVsVector(int DATA_SIZE) {
    const int SEARCH_ID = DATA_SIZE - 1; // en kötü durum: son eleman

    vector<Product> productVector;
    unordered_map<int, Product> testHashMap;

    for (int i = 0; i < DATA_SIZE; i++) {
        Product p;
        p.id = i;
        p.name = "urun" + to_string(i);
        p.category = "kategori";
        p.price = rand() % 10000;
        p.stock = rand() % 100;

        productVector.push_back(p);
        testHashMap[p.id] = p;
    }

    auto startVector = chrono::high_resolution_clock::now();

    for (Product p : productVector) {
        if (p.id == SEARCH_ID) {
            break;
        }
    }

    auto endVector = chrono::high_resolution_clock::now();
    auto vectorTime = chrono::duration_cast<chrono::microseconds>(endVector - startVector).count();

    auto startMap = chrono::high_resolution_clock::now();
    testHashMap.find(SEARCH_ID);
    auto endMap = chrono::high_resolution_clock::now();
    auto mapTime = chrono::duration_cast<chrono::microseconds>(endMap - startMap).count();

    cout << "\n===== HASH MAP VS VECTOR ARAMA TESTI =====\n";
    cout << "Veri sayisi: " << DATA_SIZE << endl;
    cout << "Vector arama suresi: " << vectorTime << " microsecond\n";
    cout << "Hash Map arama suresi: " << mapTime << " microsecond\n";
}

// priority_queue (heap) vs vector: minimum bulma karşılaştırması
// vectorde hepsini gezmek gerekiyor, heapte en acil olan zaten üstte duruyor
void performanceTestHeapVsVector(int DATA_SIZE) {
    vector<Campaign> campaignVector;
    priority_queue<Campaign> testHeap;

    for (int i = 0; i < DATA_SIZE; i++) {
        Campaign c;
        c.id = i;
        c.productId = rand() % 1000;
        c.discountRate = rand() % 70;
        c.remainingTime = rand() % 100000;

        campaignVector.push_back(c);
        testHeap.push(c);
    }

    auto startVector = chrono::high_resolution_clock::now();

    // vector'da minimum bulmak için hepsini taramak gerekiyor
    Campaign minCampaign = campaignVector[0];
    for (Campaign c : campaignVector) {
        if (c.remainingTime < minCampaign.remainingTime) {
            minCampaign = c;
        }
    }

    auto endVector = chrono::high_resolution_clock::now();
    auto vectorTime = chrono::duration_cast<chrono::microseconds>(endVector - startVector).count();

    auto startHeap = chrono::high_resolution_clock::now();
    Campaign heapTop = testHeap.top(); // O(1), direkt tepeden al
    auto endHeap = chrono::high_resolution_clock::now();
    auto heapTime = chrono::duration_cast<chrono::microseconds>(endHeap - startHeap).count();

    cout << "\n===== HEAP VS VECTOR ONCELIK TESTI =====\n";
    cout << "Veri sayisi: " << DATA_SIZE << endl;
    cout << "Vector ile en acil kampanya bulma: " << vectorTime << " microsecond\n";
    cout << "Heap ile en acil kampanya bulma: " << heapTime << " microsecond\n";
}

// std::map (BST) vs vector: fiyat aralığı sorgusu karşılaştırması
// vectorde bütün ürünlere bakılıyor, mapte fiyat aralığından başlanabiliyor
void performanceTestMapPriceRange(int DATA_SIZE) {
    vector<Product> productVector;
    map<double, vector<int>> testPriceMap;

    for (int i = 0; i < DATA_SIZE; i++) {
        Product p;
        p.id = i;
        p.name = "urun" + to_string(i);
        p.category = "kategori";
        p.price = rand() % 10000;
        p.stock = rand() % 100;

        productVector.push_back(p);
        testPriceMap[p.price].push_back(p.id);
    }

    double minPrice = 3000;
    double maxPrice = 6000;

    auto startVector = chrono::high_resolution_clock::now();

    int vectorCount = 0;
    for (Product p : productVector) {
        if (p.price >= minPrice && p.price <= maxPrice) {
            vectorCount++;
        }
    }

    auto endVector = chrono::high_resolution_clock::now();
    auto vectorTime = chrono::duration_cast<chrono::microseconds>(endVector - startVector).count();

    auto startMap = chrono::high_resolution_clock::now();

    int mapCount = 0;
    // lower_bound ile direkt aralığın başına atla, gereksiz elemanlar taranmıyor
    for (auto it = testPriceMap.lower_bound(minPrice); it != testPriceMap.end() && it->first <= maxPrice; ++it) {
        mapCount += it->second.size();
    }

    auto endMap = chrono::high_resolution_clock::now();
    auto mapTime = chrono::duration_cast<chrono::microseconds>(endMap - startMap).count();

    cout << "\n===== FIYAT ARALIGI TESTI =====\n";
    cout << "Veri sayisi: " << DATA_SIZE << endl;
    cout << "Vector fiyat araligi arama: " << vectorTime << " microsecond\n";
    cout << "Map/BST fiyat araligi arama: " << mapTime << " microsecond\n";
    cout << "Bulunan urun sayisi: " << mapCount << endl;
}

// kullanıcıdan veri boyutu al ve üç testi çalıştır
void runPerformanceTests() {
    int choice;
    int DATA_SIZE;

    cout << "\n===== VERI BOYUTU SEC =====\n";
    cout << "1. Kucuk veri (1000)\n";
    cout << "2. Orta veri (10000)\n";
    cout << "3. Buyuk veri (100000)\n";
    cout << "Boyut: ";
    cin >> choice;

    switch (choice) {
        case 1:
            DATA_SIZE = 1000;
        break;

        case 2:
            DATA_SIZE = 10000;
        break;

        case 3:
            DATA_SIZE = 100000;
        break;

        default:
            cout << "Gecersiz secim. Varsayilan olarak orta veri kullanildi.\n";
        DATA_SIZE = 10000;
    }

    performanceTestHashMapVsVector(DATA_SIZE);
    performanceTestHeapVsVector(DATA_SIZE);
    performanceTestMapPriceRange(DATA_SIZE);
}

void menu() {
    int choice;

    do {
        cout << "\n===== FLASH SALE DATA STRUCTURES SYSTEM =====\n";
        cout << "1. Urun ekle\n";
        cout << "2. Urun ara\n";
        cout << "3. Fiyat araligina gore urun listele\n";
        cout << "4. Kampanya ekle\n";
        cout << "5. En acil kampanyayi goster\n";
        cout << "6. En acil kampanyayi bitir\n";
        cout << "7. Siparis ekle\n";
        cout << "8. Siparis isle\n";
        cout << "9. Urun fiyati guncelle\n";
        cout << "10. Son islemi geri al\n";
        cout << "11. Kampanya gecmisini goster\n";
        cout << "12. Performans testlerini calistir\n";
        cout << "13. Urunler arasinda iliski ekle\n";
        cout << "14. Onerilen urunleri goster\n";
        cout << "15. Urun sil\n";
        cout << "0. Cikis\n";
        cout << "Secim: ";
        cin >> choice;

        switch (choice) {
            case 1:
                addProduct();
                break;
            case 2:
                findProduct();
                break;
            case 3:
                listProductsByPriceRange();
                break;
            case 4:
                addCampaign();
                break;
            case 5:
                showUrgentCampaign();
                break;
            case 6:
                finishUrgentCampaign();
                break;
            case 7:
                addOrder();
                break;
            case 8:
                processOrder();
                break;
            case 9:
                updateProductPrice();
                break;
            case 10:
                undoLastAction();
                break;
            case 11:
                showCampaignHistory();
                break;
            case 12:
                runPerformanceTests();
                break;
            case 13:
                addProductRelation();
            break;

            case 14:
                showRelatedProducts();
            break;
            case 15:
                deleteProduct();
            break;
            case 0:
                cout << "Program kapatiliyor...\n";
                break;
            default:
                cout << "Gecersiz secim.\n";
        }

    } while (choice != 0);
}

int main() {
    loadProductsFromJson(); // varsa önceki verileri yükle

    menu();

    saveProductsToJson(); // çıkarken kaydet

    return 0;
}