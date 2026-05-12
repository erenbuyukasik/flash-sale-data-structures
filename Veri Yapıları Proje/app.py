import subprocess
import threading
import json
import os
import re
from flask import Flask, request, jsonify, render_template

app = Flask(__name__)

# Proje kök dizini (app.py'nin bulunduğu klasör)
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
EXE_PATH = os.path.join(BASE_DIR, "flash_sale.exe")
PRODUCTS_JSON = os.path.join(BASE_DIR, "products.json")

# MSYS2 DLL'lerini PATH'e ekle
MSYS2_BIN = r"C:\msys64\mingw64\bin"
if os.path.isdir(MSYS2_BIN) and MSYS2_BIN not in os.environ.get("PATH", ""):
    os.environ["PATH"] = MSYS2_BIN + os.pathsep + os.environ.get("PATH", "")

process_lock = threading.Lock()

class CppEngine:
    def __init__(self):
        self.proc = subprocess.Popen(
            [EXE_PATH],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            cwd=BASE_DIR
        )
        self.read_until_prompt() # İlk açılıştaki menüyü temizle

    def read_until_prompt(self):
        out = bytearray()
        target = b"Secim: "
        while True:
            char = self.proc.stdout.read(1)
            if not char:
                break
            out.extend(char)
            if out.endswith(target):
                break
        return out.decode('utf-8', errors='replace')

    def run_command(self, inputs: list) -> str:
        with process_lock:
            # Girdileri C++'a gönder
            full_input = "\n".join(str(x) for x in inputs) + "\n"
            self.proc.stdin.write(full_input.encode('utf-8', errors='replace'))
            self.proc.stdin.flush()
            
            # C++'ın işleyip tekrar "Secim: " sorusuna dönmesini bekle
            out = self.read_until_prompt()
            return out

# Global persistent engine
engine = None
def get_engine():
    global engine
    if engine is None or engine.proc.poll() is not None:
        engine = CppEngine()
    return engine

def run_cpp(inputs: list, timeout: float = 5.0) -> str:
    """
    Kalıcı C++ motoruna komut gönderir ve çıktısını alır.
    """
    if not os.path.isfile(EXE_PATH):
        return f"[HATA] flash_sale.exe bulunamadı: {EXE_PATH}"

    return get_engine().run_command(inputs)


def parse_output(raw: str) -> str:
    """Menü başlık satırlarını ve gereksiz boşlukları temizler."""
    lines = raw.split("\n")
    clean = []
    skip_patterns = [
        "===== FLASH SALE DATA STRUCTURES SYSTEM =====",
        "1. Urun ekle",
        "2. Urun ara",
        "3. Fiyat araligina gore urun listele",
        "4. Kampanya ekle",
        "5. En acil kampanyayi goster",
        "6. En acil kampanyayi bitir",
        "7. Siparis ekle",
        "8. Siparis isle",
        "9. Urun fiyati guncelle",
        "10. Son islemi geri al",
        "11. Kampanya gecmisini goster",
        "12. Performans testlerini calistir",
        "13. Urunler arasinda iliski ekle",
        "14. Onerilen urunleri goster",
        "15. Urun sil",
        "0. Cikis",
        "Secim:",
        "Program kapatiliyor",
        "Kayitli urunler products.json",
        "Urunler products.json",
    ]
    for line in lines:
        stripped = line.strip()
        if any(p in stripped for p in skip_patterns):
            continue
        if stripped:
            clean.append(stripped)
    return "\n".join(clean)


def load_products_from_json():
    """products.json'u oku ve liste olarak döndür."""
    if not os.path.exists(PRODUCTS_JSON):
        return []
    try:
        with open(PRODUCTS_JSON, "r", encoding="utf-8") as f:
            return json.load(f)
    except Exception:
        return []


# ─────────────────────────────────────────
# ROUTES
# ─────────────────────────────────────────

@app.route("/")
def index():
    return render_template("index.html")


@app.route("/api/products", methods=["GET"])
def get_products():
    products = load_products_from_json()
    return jsonify({"success": True, "products": products})


@app.route("/api/products/add", methods=["POST"])
def add_product():
    data = request.json
    
    # Validation: Prevent infinite loop if ID already exists
    products = load_products_from_json()
    if any(p["id"] == data["id"] for p in products):
        return jsonify({"success": False, "message": "Bu ID'ye sahip bir urun zaten var. Tekrar eklenemez."})

    # Validation: Prevent space causing cin to desync
    safe_name = str(data["name"]).replace(" ", "_")
    safe_category = str(data["category"]).replace(" ", "_")

    inputs = [
        1,
        data["id"],
        safe_name,
        safe_category,
        data["price"],
        data["stock"],
    ]
    raw = run_cpp(inputs)
    output = parse_output(raw)
    success = "basariyla eklendi" in raw
    return jsonify({"success": success, "message": output})


@app.route("/api/products/find", methods=["POST"])
def find_product():
    data = request.json
    inputs = [2, data["id"]]
    raw = run_cpp(inputs)
    output = parse_output(raw)
    success = "bulundu" in raw
    return jsonify({"success": success, "message": output})


@app.route("/api/products/delete", methods=["POST"])
def delete_product():
    data = request.json
    
    products = load_products_from_json()
    if not any(p["id"] == data["id"] for p in products):
        return jsonify({"success": False, "message": "Urun bulunamadi."})

    inputs = [15, data["id"]]
    raw = run_cpp(inputs)
    output = parse_output(raw)
    success = "silindi" in raw
    return jsonify({"success": success, "message": output})


@app.route("/api/products/price-range", methods=["POST"])
def price_range():
    data = request.json
    inputs = [3, data["minPrice"], data["maxPrice"]]
    raw = run_cpp(inputs)
    output = parse_output(raw)
    return jsonify({"success": True, "message": output})


@app.route("/api/products/update-price", methods=["POST"])
def update_price():
    data = request.json
    inputs = [9, data["id"], data["newPrice"]]
    raw = run_cpp(inputs)
    output = parse_output(raw)
    success = "guncellendi" in raw
    return jsonify({"success": success, "message": output})


@app.route("/api/campaigns/add", methods=["POST"])
def add_campaign():
    data = request.json

    # Validation: Prevent infinite loop if product doesn't exist
    products = load_products_from_json()
    if not any(p["id"] == data["productId"] for p in products):
        return jsonify({"success": False, "message": "Bu ID'ye ait urun yok."})

    inputs = [
        4,
        data["id"],
        data["productId"],
        data["discountRate"],
        data["remainingTime"],
    ]
    raw = run_cpp(inputs)
    output = parse_output(raw)
    success = "eklendi" in raw
    return jsonify({"success": success, "message": output})


@app.route("/api/campaigns/urgent", methods=["GET"])
def urgent_campaign():
    raw = run_cpp([5])
    output = parse_output(raw)
    success = "kampanya" in raw.lower() and "yok" not in raw
    return jsonify({"success": success, "message": output})


@app.route("/api/campaigns/finish", methods=["POST"])
def finish_campaign():
    raw = run_cpp([6])
    output = parse_output(raw)
    success = "tamamlandi" in raw
    return jsonify({"success": success, "message": output})


@app.route("/api/campaigns/history", methods=["GET"])
def campaign_history():
    raw = run_cpp([11])
    output = parse_output(raw)
    return jsonify({"success": True, "message": output})


@app.route("/api/orders/add", methods=["POST"])
def add_order():
    data = request.json

    # Validation: Prevent infinite loop if product doesn't exist
    products = load_products_from_json()
    if not any(p["id"] == data["productId"] for p in products):
        return jsonify({"success": False, "message": "Bu urun bulunamadi."})

    is_vip = 1 if data.get("isVip") else 0
    inputs = [7, data["id"], data["customerId"], data["productId"], is_vip]
    if is_vip:
        inputs.append(data.get("priority", 1))
    raw = run_cpp(inputs)
    output = parse_output(raw)
    success = "eklendi" in raw
    return jsonify({"success": success, "message": output})


@app.route("/api/orders/process", methods=["POST"])
def process_order():
    raw = run_cpp([8])
    output = parse_output(raw)
    success = "islendi" in raw
    return jsonify({"success": success, "message": output})


@app.route("/api/undo", methods=["POST"])
def undo():
    raw = run_cpp([10])
    output = parse_output(raw)
    success = "geri alindi" in raw
    return jsonify({"success": success, "message": output})


@app.route("/api/relations/add", methods=["POST"])
def add_relation():
    data = request.json

    # Validation: Prevent infinite loop if products don't exist
    products = load_products_from_json()
    p_ids = [p["id"] for p in products]
    if data["mainProductId"] not in p_ids or data["relatedProductId"] not in p_ids:
        return jsonify({"success": False, "message": "Urunlerden biri bulunamadi. Iliski eklenemedi."})

    inputs = [13, data["mainProductId"], data["relatedProductId"]]
    raw = run_cpp(inputs)
    output = parse_output(raw)
    success = "eklendi" in raw
    return jsonify({"success": success, "message": output})


@app.route("/api/relations/show", methods=["POST"])
def show_relations():
    data = request.json
    inputs = [14, data["productId"]]
    raw = run_cpp(inputs)
    output = parse_output(raw)
    return jsonify({"success": True, "message": output})


@app.route("/api/performance", methods=["POST"])
def performance():
    data = request.json
    size_choice = data.get("sizeChoice", 2)
    inputs = [12, size_choice]
    raw = run_cpp(inputs, timeout=30.0)
    output = parse_output(raw)

    # Sayısal sonuçları parse et
    results = {}
    for line in raw.split("\n"):
        m = re.search(r"Vector arama suresi:\s*(\d+)", line)
        if m:
            results["vectorSearch"] = int(m.group(1))
        m = re.search(r"Hash Map arama suresi:\s*(\d+)", line)
        if m:
            results["hashMapSearch"] = int(m.group(1))
        m = re.search(r"Vector ile en acil kampanya bulma:\s*(\d+)", line)
        if m:
            results["vectorHeap"] = int(m.group(1))
        m = re.search(r"Heap ile en acil kampanya bulma:\s*(\d+)", line)
        if m:
            results["heapSearch"] = int(m.group(1))
        m = re.search(r"Vector fiyat araligi arama:\s*(\d+)", line)
        if m:
            results["vectorPrice"] = int(m.group(1))
        m = re.search(r"Map/BST fiyat araligi arama:\s*(\d+)", line)
        if m:
            results["mapPrice"] = int(m.group(1))

    return jsonify({"success": True, "message": output, "results": results})


if __name__ == "__main__":
    app.run(debug=True, port=5050)
