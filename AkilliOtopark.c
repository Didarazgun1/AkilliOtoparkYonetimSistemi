#include "AkilliOtopark.h"
#include "performance_test.h"
#include <ctype.h>

Arac* karmadaAra(KarmaTablo* kt, const char* plaka);

int plakaGecerliMi(const char* plaka) {
    int uzunluk = strlen(plaka);

    if (uzunluk < 5 || uzunluk > 14)
        return 0;

    if (!isdigit(plaka[0]) || !isdigit(plaka[1]))
        return 0;

    for (int i = 0; plaka[i] != '\0'; i++) {

        if (plaka[i] == ' ')
            return 0;

        if (!(isdigit((unsigned char)plaka[i]) ||
              (plaka[i] >= 'A' && plaka[i] <= 'Z') ||
              (unsigned char)plaka[i] >= 128)) {
            return 0;
        }
    }

    return 1;
}

// ==========================================
// REZERVASYON SISTEMI (Bagli Liste)
// ==========================================
typedef struct Rezervasyon {
    int rezervasyonId;
    char plaka[15];
    char adSoyad[50];
    char telefon[20];
    int parkYeriNo;
    time_t rezervasyonZamani;
    struct Rezervasyon* sonraki;
} Rezervasyon;

Rezervasyon* rezervasyonListesi = NULL;
int rezervasyonSayaci = 0;

Rezervasyon* rezervasyonAra(const char* plaka) {
    Rezervasyon* mevcut = rezervasyonListesi;
    while (mevcut != NULL) {
        if (strcmp(mevcut->plaka, plaka) == 0) return mevcut;
        mevcut = mevcut->sonraki;
    }
    return NULL;
}

int parkYeriRezerveMi(int parkYeriNo) {
    Rezervasyon* mevcut = rezervasyonListesi;
    while (mevcut != NULL) {
        if (mevcut->parkYeriNo == parkYeriNo) return 1;
        mevcut = mevcut->sonraki;
    }
    return 0;
}

void rezervasyonlariTemizle() {
    Rezervasyon* mevcut = rezervasyonListesi;
    while (mevcut != NULL) {
        Rezervasyon* gecici = mevcut;
        mevcut = mevcut->sonraki;
        free(gecici);
    }
    rezervasyonListesi = NULL;
}

int rezervasyonSil(const char* plaka) {
    Rezervasyon* mevcut = rezervasyonListesi;
    Rezervasyon* onceki = NULL;

    while (mevcut != NULL && strcmp(mevcut->plaka, plaka) != 0) {
        onceki = mevcut;
        mevcut = mevcut->sonraki;
    }

    if (mevcut == NULL) return 0;

    if (onceki == NULL) rezervasyonListesi = mevcut->sonraki;
    else onceki->sonraki = mevcut->sonraki;

    free(mevcut);
    return 1;
}

int rezervasyonEkle(Otopark* otopark, Rezervasyon yeniRezervasyon) {
    if (rezervasyonAra(yeniRezervasyon.plaka) != NULL) return -1;
    if (karmadaAra(&otopark->aracHash, yeniRezervasyon.plaka) != NULL) return -2;

    if (yeniRezervasyon.parkYeriNo < 1 || yeniRezervasyon.parkYeriNo > otopark->toplamKapasite) return -3;

    int yerIndex = yeniRezervasyon.parkYeriNo - 1;
    if (otopark->parkYerleri[yerIndex].durum == DOLU) return -4;
    if (parkYeriRezerveMi(yeniRezervasyon.parkYeriNo)) return -5;

    Rezervasyon* yeni = (Rezervasyon*)malloc(sizeof(Rezervasyon));
    if (yeni == NULL) return 0;

    yeniRezervasyon.rezervasyonId = ++rezervasyonSayaci;
    *yeni = yeniRezervasyon;
    yeni->sonraki = NULL;

    if (rezervasyonListesi == NULL) {
        rezervasyonListesi = yeni;
    } else {
        Rezervasyon* mevcut = rezervasyonListesi;
        while (mevcut->sonraki != NULL) mevcut = mevcut->sonraki;
        mevcut->sonraki = yeni;
    }

    return 1;
}

void rezervasyonlariYazdir() {
    printf("\n--- REZERVASYON LISTESI ---\n");

    if (rezervasyonListesi == NULL) {
        printf("Kayitli rezervasyon bulunmuyor.\n");
        return;
    }

    printf("-----------------------------------------------------------------------------------------\n");
    printf("| ID   | Plaka      | Ad Soyad             | Telefon      | Yer | Tarih             |\n");
    printf("-----------------------------------------------------------------------------------------\n");

    Rezervasyon* mevcut = rezervasyonListesi;

    while (mevcut != NULL) {
        char tarih[25] = "Tarih yok";
        struct tm* zamanBilgisi = localtime(&mevcut->rezervasyonZamani);

        if (zamanBilgisi != NULL) {
            strftime(tarih, sizeof(tarih), "%d/%m/%Y %H:%M", zamanBilgisi);
        }

        printf("| %-4d | %-10s | %-20s | %-12s | %-3d | %-17s |\n",
               mevcut->rezervasyonId,
               mevcut->plaka,
               mevcut->adSoyad,
               mevcut->telefon,
               mevcut->parkYeriNo,
               tarih);

        mevcut = mevcut->sonraki;
    }

    printf("-----------------------------------------------------------------------------------------\n");
}

// ==========================================
// 1. BAĞIL LİSTE (Aktif Araçlar)
// ==========================================
BagilDugum* dugumOlustur(Arac arac) {
    BagilDugum* yeniDugum = (BagilDugum*)malloc(sizeof(BagilDugum));
    if (!yeniDugum) return NULL;
    yeniDugum->veri = arac;
    yeniDugum->sonraki = NULL;
    return yeniDugum;
}

void sonaEkle(BagilDugum** bas, Arac arac) {
    BagilDugum* yeniDugum = dugumOlustur(arac);
    if (*bas == NULL) {
        *bas = yeniDugum;
        return;
    }
    BagilDugum* gecici = *bas;
    while (gecici->sonraki != NULL) {
        gecici = gecici->sonraki;
    }
    gecici->sonraki = yeniDugum;
}

int dugumSil(BagilDugum** bas, const char* plaka) {
    if (*bas == NULL) return 0;

    if (strcmp((*bas)->veri.plaka, plaka) == 0) {
        BagilDugum* gecici = *bas;
        *bas = (*bas)->sonraki;
        free(gecici);
        return 1;
    }

    BagilDugum* mevcut = *bas;
    while (mevcut->sonraki != NULL && strcmp(mevcut->sonraki->veri.plaka, plaka) != 0) {
        mevcut = mevcut->sonraki;
    }

    if (mevcut->sonraki == NULL) return 0;

    BagilDugum* gecici = mevcut->sonraki;
    mevcut->sonraki = gecici->sonraki;
    free(gecici);
    return 1;
}

void listeyiTemizle(BagilDugum** bas) {
    BagilDugum* mevcut = *bas;
    BagilDugum* sonraki;
    while (mevcut != NULL) {
        sonraki = mevcut->sonraki;
        free(mevcut);
        mevcut = sonraki;
    }
    *bas = NULL;
}

// ==========================================
// 2. YIĞIN (STACK) - İşlem Geçmişi
// ==========================================
void yiginBaslat(Yigin* y) { y->tepe = -1; }
int yiginBosMu(Yigin* y) { return y->tepe == -1; }
int yiginDoluMu(Yigin* y) { return y->tepe == MAX_YIGIN_BOYUTU - 1; }

int yiginaEkle(Yigin* y, IslemKaydi kayit) {
    if (yiginDoluMu(y)) return 0;
    y->elemanlar[++(y->tepe)] = kayit;
    return 1;
}

IslemKaydi yigindanCikar(Yigin* y) {
    IslemKaydi bosKayit = {0};
    if (yiginBosMu(y)) return bosKayit;
    return y->elemanlar[(y->tepe)--];
}

// ==========================================
// 3. KUYRUK (QUEUE) - Bekleme
// ==========================================
void kuyrukBaslat(Kuyruk* k) {
    k->on = 0;
    k->arka = -1;
    k->boyut = 0;
}
int kuyrukBosMu(Kuyruk* k) { return k->boyut == 0; }
int kuyrukDoluMu(Kuyruk* k) { return k->boyut == MAX_KUYRUK_BOYUTU; }

int kuyrugaEkle(Kuyruk* k, Arac arac) {
    if (kuyrukDoluMu(k)) return 0;
    k->arka = (k->arka + 1) % MAX_KUYRUK_BOYUTU;
    k->elemanlar[k->arka] = arac;
    k->boyut++;
    return 1;
}

Arac kuyruktanCikar(Kuyruk* k) {
    Arac bosArac = {0};
    if (kuyrukBosMu(k)) return bosArac;
    Arac arac = k->elemanlar[k->on];
    k->on = (k->on + 1) % MAX_KUYRUK_BOYUTU;
    k->boyut--;
    return arac;
}

// ==========================================
// 4. ÖNCELİKLİ KUYRUK (MIN-HEAP)
// ==========================================
void okBaslat(OncelikliKuyruk* ok) { ok->boyut = 0; }
int okBosMu(OncelikliKuyruk* ok) { return ok->boyut == 0; }

void takas(Arac* a, Arac* b) {
    Arac gecici = *a; *a = *b; *b = gecici;
}

void yukariYig(OncelikliKuyruk* ok, int indeks) {
    if (indeks && ok->elemanlar[(indeks - 1) / 2].oncelik > ok->elemanlar[indeks].oncelik) {
        takas(&ok->elemanlar[(indeks - 1) / 2], &ok->elemanlar[indeks]);
        yukariYig(ok, (indeks - 1) / 2);
    }
}

void asagiYig(OncelikliKuyruk* ok, int indeks) {
    int enKucuk = indeks;
    int sol = 2 * indeks + 1;
    int sag = 2 * indeks + 2;

    if (sol < ok->boyut && ok->elemanlar[sol].oncelik < ok->elemanlar[enKucuk].oncelik)
        enKucuk = sol;
    if (sag < ok->boyut && ok->elemanlar[sag].oncelik < ok->elemanlar[enKucuk].oncelik)
        enKucuk = sag;

    if (enKucuk != indeks) {
        takas(&ok->elemanlar[indeks], &ok->elemanlar[enKucuk]);
        asagiYig(ok, enKucuk);
    }
}

int okEkle(OncelikliKuyruk* ok, Arac arac) {
    if (ok->boyut == MAX_OK_BOYUTU) return 0;
    ok->elemanlar[ok->boyut] = arac;
    yukariYig(ok, ok->boyut);
    ok->boyut++;
    return 1;
}

Arac okCikar(OncelikliKuyruk* ok) {
    Arac bosArac = {0};
    if (ok->boyut <= 0) return bosArac;
    if (ok->boyut == 1) {
        ok->boyut--;
        return ok->elemanlar[0];
    }
    Arac kok = ok->elemanlar[0];
    ok->elemanlar[0] = ok->elemanlar[ok->boyut - 1];
    ok->boyut--;
    asagiYig(ok, 0);
    return kok;
}

// ==========================================
// 5. KARMA TABLO (HASH TABLE)
// ==========================================
void karmaTabloBaslat(KarmaTablo* kt) {
    for (int i = 0; i < KARMA_TABLO_BOYUTU; i++) kt->sepetler[i] = NULL;
}

unsigned int karmaFonksiyonu(const char* plaka) {
    unsigned int karma = 0;
    while (*plaka) {
        karma = (karma * 31) + *plaka;
        plaka++;
    }
    return karma % KARMA_TABLO_BOYUTU;
}

void karmayaEkle(KarmaTablo* kt, Arac arac) {
    unsigned int indeks = karmaFonksiyonu(arac.plaka);
    KarmaDugum* yeniDugum = (KarmaDugum*)malloc(sizeof(KarmaDugum));
    yeniDugum->veri = arac;
    yeniDugum->sonraki = kt->sepetler[indeks];
    kt->sepetler[indeks] = yeniDugum;
}

Arac* karmadaAra(KarmaTablo* kt, const char* plaka) {
    unsigned int indeks = karmaFonksiyonu(plaka);
    KarmaDugum* mevcut = kt->sepetler[indeks];
    while (mevcut != NULL) {
        if (strcmp(mevcut->veri.plaka, plaka) == 0) return &(mevcut->veri);
        mevcut = mevcut->sonraki;
    }
    return NULL;
}

int karmadanSil(KarmaTablo* kt, const char* plaka) {
    unsigned int indeks = karmaFonksiyonu(plaka);
    KarmaDugum* mevcut = kt->sepetler[indeks];
    KarmaDugum* onceki = NULL;
    while (mevcut != NULL && strcmp(mevcut->veri.plaka, plaka) != 0) {
        onceki = mevcut;
        mevcut = mevcut->sonraki;
    }
    if (mevcut == NULL) return 0;
    if (onceki == NULL) kt->sepetler[indeks] = mevcut->sonraki;
    else onceki->sonraki = mevcut->sonraki;
    free(mevcut);
    return 1;
}

void karmaTabloTemizle(KarmaTablo* kt) {
    for (int i = 0; i < KARMA_TABLO_BOYUTU; i++) {
        KarmaDugum* mevcut = kt->sepetler[i];
        while (mevcut != NULL) {
            KarmaDugum* gecici = mevcut;
            mevcut = mevcut->sonraki;
            free(gecici);
        }
        kt->sepetler[i] = NULL;
    }
}

// ==========================================
// 6. ÇİZGE (GRAPH) - Kat Yönetimi
// ==========================================
void katCizgesiBaslat(KatCizge* cizge, int katSayisi, int katBasinaKapasite) {
    cizge->katSayisi = katSayisi + 2 > MAX_KAT ? MAX_KAT : katSayisi + 2;

    // 0: Giriş
    cizge->katlar[0].katNo = 0;
    strcpy(cizge->katlar[0].katAdi, "Giris Kapisi");
    cizge->katlar[0].kapasite = 0;
    cizge->katlar[0].doluYerSayisi = 0;
    cizge->katlar[0].komsuSayisi = 0;

    // Katlar
    for (int i = 1; i <= katSayisi; i++) {
        cizge->katlar[i].katNo = i;
        sprintf(cizge->katlar[i].katAdi, "Kat %d", i);
        cizge->katlar[i].kapasite = katBasinaKapasite;
        cizge->katlar[i].doluYerSayisi = 0;
        cizge->katlar[i].baslangicIndex = (i - 1) * katBasinaKapasite;
        cizge->katlar[i].bitisIndex = i * katBasinaKapasite - 1;
        cizge->katlar[i].komsuSayisi = 0;
    }

    // Çıkış
    int cikisIndex = katSayisi + 1;
    cizge->katlar[cikisIndex].katNo = cikisIndex;
    strcpy(cizge->katlar[cikisIndex].katAdi, "Cikis Kapisi");
    cizge->katlar[cikisIndex].kapasite = 0;
    cizge->katlar[cikisIndex].doluYerSayisi = 0;
    cizge->katlar[cikisIndex].komsuSayisi = 0;
}

void kenarEkle(KatCizge* cizge, int kat1, int kat2) {
    if (kat1 < 0 || kat1 >= cizge->katSayisi || kat2 < 0 || kat2 >= cizge->katSayisi) return;
    KatDugum* d1 = &cizge->katlar[kat1];
    KatDugum* d2 = &cizge->katlar[kat2];

    for (int i = 0; i < d1->komsuSayisi; i++) {
        if (d1->komsular[i] == d2) return;
    }

    if (d1->komsuSayisi < MAX_KAT) d1->komsular[d1->komsuSayisi++] = d2;
    if (d2->komsuSayisi < MAX_KAT) d2->komsular[d2->komsuSayisi++] = d1;
}

KatDugum* katGetir(KatCizge* cizge, int katNo) {
    if (katNo < 0 || katNo >= cizge->katSayisi) return NULL;
    return &cizge->katlar[katNo];
}

const char* katTuruMetni(int katNo) {
    if (katNo == 1) return "Normal / Abone Kati";
    if (katNo == 2) return "Engelli Kati";
    if (katNo == 3) return "VIP / Acil Kati";
    return "Genel Kat";
}

int onceligeGoreHedefKat(OncelikTipi oncelik) {
    if (oncelik == ENGELLI) return 2;
    if (oncelik == VIP || oncelik == ACIL) return 3;
    return 1;
}

int kattaBosYerBul(Otopark* otopark, int katNo) {
    KatDugum* kat = katGetir(&otopark->katGrafigi, katNo);
    if (kat == NULL) return -1;

    if (kat->kapasite <= 0 || kat->doluYerSayisi >= kat->kapasite) return -1;

    for (int i = kat->baslangicIndex; i <= kat->bitisIndex; i++) {
        if (i < otopark->toplamKapasite &&
            otopark->parkYerleri[i].durum == BOS &&
            !parkYeriRezerveMi(otopark->parkYerleri[i].yerNo)) {
            return i;
        }
    }

    return -1;
}

int parkYeriOnceligeUygunMu(Otopark* otopark, int parkYeriNo, OncelikTipi oncelik) {
    if (parkYeriNo < 1 || parkYeriNo > otopark->toplamKapasite) return 0;

    int katNo = otopark->parkYerleri[parkYeriNo - 1].katNo;
    int hedefKat = onceligeGoreHedefKat(oncelik);

    return katNo == hedefKat;
}

// ==========================================
// 7. BST (BINARY SEARCH TREE)
// ==========================================
BstDugum* bstDugumOlustur(Arac arac) {
    BstDugum* yeni = (BstDugum*)malloc(sizeof(BstDugum));
    yeni->veri = arac;
    yeni->sol = NULL;
    yeni->sag = NULL;
    return yeni;
}

BstDugum* bstEkle(BstDugum* kok, Arac arac) {
    if (kok == NULL) return bstDugumOlustur(arac);
    if (strcmp(arac.plaka, kok->veri.plaka) < 0)
        kok->sol = bstEkle(kok->sol, arac);
    else if (strcmp(arac.plaka, kok->veri.plaka) > 0)
        kok->sag = bstEkle(kok->sag, arac);
    // Eşitse eklemiyoruz
    return kok;
}

BstDugum* bstMinDeger(BstDugum* dugum) {
    BstDugum* mevcut = dugum;
    while (mevcut && mevcut->sol != NULL) mevcut = mevcut->sol;
    return mevcut;
}

BstDugum* bstSil(BstDugum* kok, const char* plaka) {
    if (kok == NULL) return kok;
    if (strcmp(plaka, kok->veri.plaka) < 0)
        kok->sol = bstSil(kok->sol, plaka);
    else if (strcmp(plaka, kok->veri.plaka) > 0)
        kok->sag = bstSil(kok->sag, plaka);
    else {
        if (kok->sol == NULL) {
            BstDugum* temp = kok->sag;
            free(kok);
            return temp;
        } else if (kok->sag == NULL) {
            BstDugum* temp = kok->sol;
            free(kok);
            return temp;
        }
        BstDugum* temp = bstMinDeger(kok->sag);
        kok->veri = temp->veri;
        kok->sag = bstSil(kok->sag, temp->veri.plaka);
    }
    return kok;
}

const char* oncelikMetni(OncelikTipi tip) {
    switch(tip) {
        case ACIL: return "Acil";
        case ENGELLI: return "Engelli";
        case VIP: return "VIP";
        case ABONE: return "Abone";
        case NORMAL: return "Normal";
        default: return "Bilinmiyor";
    }
}

void bstInOrderYazdir(BstDugum* kok) {
    if (kok != NULL) {
        bstInOrderYazdir(kok->sol);
        printf("| %-10s | %-10s | %-10s | %-8d |\n",
               kok->veri.plaka, kok->veri.aracTipi, oncelikMetni(kok->veri.oncelik), kok->veri.parkYeriNo);
        bstInOrderYazdir(kok->sag);
    }
}

void bstTemizle(BstDugum* kok) {
    if (kok != NULL) {
        bstTemizle(kok->sol);
        bstTemizle(kok->sag);
        free(kok);
    }
}

// ==========================================
// 8. OTOPARK ANA YAPI VE İŞ MANTIĞI
// ==========================================
void otoparkBaslat(Otopark* otopark, int kapasite) {
    otopark->toplamKapasite = kapasite;
    otopark->doluYerSayisi = 0;
    otopark->islemSayaci = 0;
    otopark->toplamKazanilanPara = 0;
    otopark->gelirNormal = 0;
    otopark->gelirAbone = 0;
    otopark->gelirEngelli = 0;
    otopark->gelirVIP = 0;
    otopark->gelirAcil = 0;

    otopark->parkYerleri = (ParkYeri*)malloc(sizeof(ParkYeri) * kapasite);
    for (int i = 0; i < kapasite; i++) {
        otopark->parkYerleri[i].yerNo = i + 1;
        otopark->parkYerleri[i].katNo = (i / 10) + 1;
        otopark->parkYerleri[i].durum = BOS;
        strcpy(otopark->parkYerleri[i].aracPlaka, "");
    }

    karmaTabloBaslat(&otopark->aracHash);
    karmaTabloBaslat(&otopark->aboneHash);
    otopark->aktifAraclarList = NULL;
    otopark->aracBst = NULL;
    kuyrukBaslat(&otopark->beklemeKuyrugu);
    okBaslat(&otopark->oncelikliKuyruk);
    yiginBaslat(&otopark->islemGecmisi);

    int katBasinaKapasite = 10;
    int katSayisi = kapasite / katBasinaKapasite;
    if (katSayisi == 0) katSayisi = 1;
    katCizgesiBaslat(&otopark->katGrafigi, katSayisi, katBasinaKapasite);

    // Çizge kenarlarını ekle
    // Yol akışı: Giriş -> Kat 1 -> Kat 2 -> Kat 3 -> Çıkış
    kenarEkle(&otopark->katGrafigi, 0, 1); // Giriş -> Kat 1

    for (int i = 1; i < katSayisi; i++) {
        kenarEkle(&otopark->katGrafigi, i, i + 1); // Katlar arası bağlantı
    }

    kenarEkle(&otopark->katGrafigi, katSayisi, katSayisi + 1); // Son Kat -> Çıkış
}

void otoparkTemizle(Otopark* otopark) {
    if (otopark->parkYerleri) free(otopark->parkYerleri);
    listeyiTemizle(&otopark->aktifAraclarList);
    karmaTabloTemizle(&otopark->aracHash);
    karmaTabloTemizle(&otopark->aboneHash);
    bstTemizle(otopark->aracBst);
    rezervasyonlariTemizle();
}

int bosParkYeriBul(Otopark* otopark, OncelikTipi oncelik) {
    int hedefKat = onceligeGoreHedefKat(oncelik);
    return kattaBosYerBul(otopark, hedefKat);
}

void islemKaydet(Otopark* otopark, IslemTuru tip, Arac arac, int ucret) {
    IslemKaydi islem = {0};
    islem.islemId = ++(otopark->islemSayaci);
    islem.islemTipi = tip;
    strcpy(islem.plaka, arac.plaka);
    islem.zaman = time(NULL);
    islem.yedekArac = arac;
    islem.ucret = ucret;
    yiginaEkle(&otopark->islemGecmisi, islem);
}

int aracGiris(Otopark* otopark, Arac yeniArac) {
    if (yeniArac.girisZamani == 0) yeniArac.girisZamani = time(NULL);

    Rezervasyon* rezervasyon = rezervasyonAra(yeniArac.plaka);
    if (rezervasyon != NULL) {
        yeniArac.parkYeriNo = rezervasyon->parkYeriNo;
    }

    if (yeniArac.oncelik == NORMAL && karmadaAra(&otopark->aboneHash, yeniArac.plaka) != NULL) {
        yeniArac.oncelik = ABONE;
    }

    if (karmadaAra(&otopark->aracHash, yeniArac.plaka) != NULL) {
        return -2;
    }

    if (otopark->doluYerSayisi >= otopark->toplamKapasite) {
        if (yeniArac.oncelik == NORMAL) {
            kuyrugaEkle(&otopark->beklemeKuyrugu, yeniArac);
            return 2;
        } else {
            okEkle(&otopark->oncelikliKuyruk, yeniArac);
            return 3;
        }
    }

    int yerIndex = -1;
    if (yeniArac.parkYeriNo > 0 && yeniArac.parkYeriNo <= otopark->toplamKapasite &&
        otopark->parkYerleri[yeniArac.parkYeriNo - 1].durum == BOS &&
        parkYeriOnceligeUygunMu(otopark, yeniArac.parkYeriNo, yeniArac.oncelik)) {
        yerIndex = yeniArac.parkYeriNo - 1;
    } else {
        yeniArac.parkYeriNo = 0;
        yerIndex = bosParkYeriBul(otopark, yeniArac.oncelik);
    }

    if (yerIndex == -1) {
        if (yeniArac.oncelik == NORMAL) {
            if (kuyrugaEkle(&otopark->beklemeKuyrugu, yeniArac)) return 2;
            return 0;
        } else {
            if (okEkle(&otopark->oncelikliKuyruk, yeniArac)) return 3;
            return 0;
        }
    }

    if (yerIndex != -1) {
        yeniArac.parkYeriNo = otopark->parkYerleri[yerIndex].yerNo;
        otopark->parkYerleri[yerIndex].durum = DOLU;
        strcpy(otopark->parkYerleri[yerIndex].aracPlaka, yeniArac.plaka);
        otopark->doluYerSayisi++;

        int katNo = otopark->parkYerleri[yerIndex].katNo;
        KatDugum* kat = katGetir(&otopark->katGrafigi, katNo);
        if (kat) kat->doluYerSayisi++;

        karmayaEkle(&otopark->aracHash, yeniArac);
        sonaEkle(&otopark->aktifAraclarList, yeniArac);
        otopark->aracBst = bstEkle(otopark->aracBst, yeniArac);

        islemKaydet(otopark, ISLEM_GIRIS, yeniArac, 0);

        if (rezervasyon != NULL) {
            rezervasyonSil(yeniArac.plaka);
        }
        return 1;
    }
    return 0;
}

int aracCikis(Otopark* otopark, const char* plaka) {
    Arac* arac = karmadaAra(&otopark->aracHash, plaka);
    if (arac == NULL) return -1;

    Arac cikanArac = *arac;
    int yerIndex = cikanArac.parkYeriNo - 1;

    otopark->parkYerleri[yerIndex].durum = BOS;
    strcpy(otopark->parkYerleri[yerIndex].aracPlaka, "");
    otopark->doluYerSayisi--;

    int katNo = otopark->parkYerleri[yerIndex].katNo;
    KatDugum* kat = katGetir(&otopark->katGrafigi, katNo);
    if (kat) kat->doluYerSayisi--;

    karmadanSil(&otopark->aracHash, plaka);
    dugumSil(&otopark->aktifAraclarList, plaka);
    otopark->aracBst = bstSil(otopark->aracBst, plaka);

    double gecenSaniye = difftime(time(NULL), cikanArac.girisZamani);
    int saat = (int)ceil(gecenSaniye / 3600.0);
    if (saat < 1) saat = 1;

    int ucret = 0;
    if (cikanArac.oncelik == NORMAL) { ucret = saat * 150; otopark->gelirNormal += ucret; }
    else if (cikanArac.oncelik == ABONE) { ucret = 0; otopark->gelirAbone += ucret; }
    else if (cikanArac.oncelik == ENGELLI) { ucret = 0; otopark->gelirEngelli += ucret; }
    else if (cikanArac.oncelik == VIP) { ucret = saat * 500; otopark->gelirVIP += ucret; }
    else if (cikanArac.oncelik == ACIL) { ucret = 0; otopark->gelirAcil += ucret; }

    otopark->toplamKazanilanPara += ucret;

    printf(">>> Park suresi: %d saat\n", saat);
    printf(">>> Arac cikis ucreti: %d TL\n", ucret);

    islemKaydet(otopark, ISLEM_CIKIS, cikanArac, ucret);

    Arac kuyrukAraci;
    if (!okBosMu(&otopark->oncelikliKuyruk)) {
        kuyrukAraci = okCikar(&otopark->oncelikliKuyruk);
        kuyrukAraci.girisZamani = time(NULL);
        aracGiris(otopark, kuyrukAraci);
        return 2;
    } else if (!kuyrukBosMu(&otopark->beklemeKuyrugu)) {
        kuyrukAraci = kuyruktanCikar(&otopark->beklemeKuyrugu);
        kuyrukAraci.girisZamani = time(NULL);
        aracGiris(otopark, kuyrukAraci);
        return 3;
    }
    return 1;
}

int aracGuncelle(Otopark* otopark, const char* plaka, OncelikTipi yeniOncelik, const char* yeniTip) {
    Arac* arac = karmadaAra(&otopark->aracHash, plaka);
    if (arac == NULL) return 0;

    Arac eskiHali = *arac;
    int mevcutYerIndex = arac->parkYeriNo - 1;
    int mevcutKatNo = otopark->parkYerleri[mevcutYerIndex].katNo;
    int hedefKatNo = onceligeGoreHedefKat(yeniOncelik);

    if (mevcutKatNo != hedefKatNo) {
        int yeniYerIndex = kattaBosYerBul(otopark, hedefKatNo);

        if (yeniYerIndex == -1) {
            return -3;
        }

        otopark->parkYerleri[mevcutYerIndex].durum = BOS;
        strcpy(otopark->parkYerleri[mevcutYerIndex].aracPlaka, "");

        KatDugum* eskiKat = katGetir(&otopark->katGrafigi, mevcutKatNo);
        if (eskiKat) eskiKat->doluYerSayisi--;

        otopark->parkYerleri[yeniYerIndex].durum = DOLU;
        strcpy(otopark->parkYerleri[yeniYerIndex].aracPlaka, plaka);

        KatDugum* yeniKat = katGetir(&otopark->katGrafigi, hedefKatNo);
        if (yeniKat) yeniKat->doluYerSayisi++;

        arac->parkYeriNo = otopark->parkYerleri[yeniYerIndex].yerNo;
    }

    arac->oncelik = yeniOncelik;
    strcpy(arac->aracTipi, yeniTip);

    BagilDugum* temp = otopark->aktifAraclarList;
    while (temp) {
        if (strcmp(temp->veri.plaka, plaka) == 0) {
            temp->veri.oncelik = yeniOncelik;
            strcpy(temp->veri.aracTipi, yeniTip);
            temp->veri.parkYeriNo = arac->parkYeriNo;
            break;
        }
        temp = temp->sonraki;
    }

    BstDugum* bstTemp = otopark->aracBst;
    while (bstTemp) {
        int cmp = strcmp(plaka, bstTemp->veri.plaka);
        if (cmp == 0) {
            bstTemp->veri.oncelik = yeniOncelik;
            strcpy(bstTemp->veri.aracTipi, yeniTip);
            bstTemp->veri.parkYeriNo = arac->parkYeriNo;
            break;
        } else if (cmp < 0) bstTemp = bstTemp->sol;
        else bstTemp = bstTemp->sag;
    }

    islemKaydet(otopark, ISLEM_GUNCELLEME, eskiHali, 0);
    return 1;
}

int sonIslemiGeriAl(Otopark* otopark) {
    if (yiginBosMu(&otopark->islemGecmisi)) return 0;

    IslemKaydi sonIslem = yigindanCikar(&otopark->islemGecmisi);

    if (sonIslem.islemTipi == ISLEM_GIRIS) {
        int yerIndex = sonIslem.yedekArac.parkYeriNo - 1;
        otopark->parkYerleri[yerIndex].durum = BOS;
        strcpy(otopark->parkYerleri[yerIndex].aracPlaka, "");
        otopark->doluYerSayisi--;

        int katNo = otopark->parkYerleri[yerIndex].katNo;
        KatDugum* kat = katGetir(&otopark->katGrafigi, katNo);
        if (kat) kat->doluYerSayisi--;

        karmadanSil(&otopark->aracHash, sonIslem.plaka);
        dugumSil(&otopark->aktifAraclarList, sonIslem.plaka);
        otopark->aracBst = bstSil(otopark->aracBst, sonIslem.plaka);
        return 1;
    }
    else if (sonIslem.islemTipi == ISLEM_CIKIS) {
        int yerIndex = bosParkYeriBul(otopark, sonIslem.yedekArac.oncelik);
        if (yerIndex != -1) {
            Arac a = sonIslem.yedekArac;
            a.parkYeriNo = otopark->parkYerleri[yerIndex].yerNo;
            otopark->parkYerleri[yerIndex].durum = DOLU;
            strcpy(otopark->parkYerleri[yerIndex].aracPlaka, a.plaka);
            otopark->doluYerSayisi++;

            int katNo = otopark->parkYerleri[yerIndex].katNo;
            KatDugum* kat = katGetir(&otopark->katGrafigi, katNo);
            if (kat) kat->doluYerSayisi++;

            otopark->toplamKazanilanPara -= sonIslem.ucret;
            if (a.oncelik == NORMAL) otopark->gelirNormal -= sonIslem.ucret;
            else if (a.oncelik == ABONE) otopark->gelirAbone -= sonIslem.ucret;
            else if (a.oncelik == VIP) otopark->gelirVIP -= sonIslem.ucret;
            else if (a.oncelik == ENGELLI) otopark->gelirEngelli -= sonIslem.ucret;
            else if (a.oncelik == ACIL) otopark->gelirAcil -= sonIslem.ucret;

            karmayaEkle(&otopark->aracHash, a);
            sonaEkle(&otopark->aktifAraclarList, a);
            otopark->aracBst = bstEkle(otopark->aracBst, a);
            return 2;
        }
    }
    else if (sonIslem.islemTipi == ISLEM_GUNCELLEME) {
        Arac* arac = karmadaAra(&otopark->aracHash, sonIslem.plaka);
        if (arac != NULL) {
            int mevcutYerIndex = arac->parkYeriNo - 1;
            int eskiYerIndex = sonIslem.yedekArac.parkYeriNo - 1;

            if (mevcutYerIndex != eskiYerIndex &&
                eskiYerIndex >= 0 && eskiYerIndex < otopark->toplamKapasite &&
                otopark->parkYerleri[eskiYerIndex].durum == BOS) {

                int mevcutKatNo = otopark->parkYerleri[mevcutYerIndex].katNo;
                int eskiKatNo = otopark->parkYerleri[eskiYerIndex].katNo;

                otopark->parkYerleri[mevcutYerIndex].durum = BOS;
                strcpy(otopark->parkYerleri[mevcutYerIndex].aracPlaka, "");

                KatDugum* mevcutKat = katGetir(&otopark->katGrafigi, mevcutKatNo);
                if (mevcutKat) mevcutKat->doluYerSayisi--;

                otopark->parkYerleri[eskiYerIndex].durum = DOLU;
                strcpy(otopark->parkYerleri[eskiYerIndex].aracPlaka, sonIslem.plaka);

                KatDugum* eskiKat = katGetir(&otopark->katGrafigi, eskiKatNo);
                if (eskiKat) eskiKat->doluYerSayisi++;

                arac->parkYeriNo = sonIslem.yedekArac.parkYeriNo;
            }

            arac->oncelik = sonIslem.yedekArac.oncelik;
            strcpy(arac->aracTipi, sonIslem.yedekArac.aracTipi);

            BagilDugum* temp = otopark->aktifAraclarList;
            while (temp) {
                if (strcmp(temp->veri.plaka, sonIslem.plaka) == 0) {
                    temp->veri.oncelik = sonIslem.yedekArac.oncelik;
                    strcpy(temp->veri.aracTipi, sonIslem.yedekArac.aracTipi);
                    temp->veri.parkYeriNo = arac->parkYeriNo;
                    break;
                }
                temp = temp->sonraki;
            }

            BstDugum* bstTemp = otopark->aracBst;
            while (bstTemp) {
                int cmp = strcmp(sonIslem.plaka, bstTemp->veri.plaka);
                if (cmp == 0) {
                    bstTemp->veri.oncelik = sonIslem.yedekArac.oncelik;
                    strcpy(bstTemp->veri.aracTipi, sonIslem.yedekArac.aracTipi);
                    bstTemp->veri.parkYeriNo = arac->parkYeriNo;
                    break;
                } else if (cmp < 0) bstTemp = bstTemp->sol;
                else bstTemp = bstTemp->sag;
            }
            return 3;
        }
    }
    return -1;
}

void sentetikVeriUret(Otopark* otopark) {
    printf("Sentetik veriler (mock data) uretiliyor...\n");
    srand((unsigned int)time(NULL));

    const char* harfler = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    for (int i = 0; i < 15; i++) {
        Arac rastgeleArac = {0};
        int ilKodu = (rand() % 81) + 1;
        char h1 = harfler[rand() % 26];
        char h2 = harfler[rand() % 26];
        char h3 = harfler[rand() % 26];
        int num = (rand() % 900) + 100;

        sprintf(rastgeleArac.plaka, "%02d%c%c%c%d", ilKodu, h1, h2, h3, num);
        strcpy(rastgeleArac.aracTipi, "Standart");

        rastgeleArac.girisZamani = time(NULL) - ((rand() % 14400) + 3600);

        int r = rand() % 100;
        if (r < 60) rastgeleArac.oncelik = NORMAL;
        else if (r < 80) rastgeleArac.oncelik = ABONE;
        else if (r < 90) rastgeleArac.oncelik = VIP;
        else rastgeleArac.oncelik = ACIL; // Acil araca test verisi atadık

        rastgeleArac.parkYeriNo = 0;
        aracGiris(otopark, rastgeleArac);
    }
    otopark->gelirNormal = (rand() % 10 + 5) * 150;
    otopark->gelirAbone = 0;
    otopark->gelirVIP = (rand() % 5 + 1) * 500;
    otopark->toplamKazanilanPara = otopark->gelirNormal + otopark->gelirAbone + otopark->gelirVIP;

    printf("15 Adet sentetik arac otoparka yerlestirildi ve gecmis bakiye olusturuldu.\n");
}

// ==========================================
// 9. KULLANICI ARAYÜZÜ (KONSOL)
// ==========================================
void ekranTemizle() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void aracYazdir(Arac* arac) {
    if (!arac) return;
    printf("| %-10s | %-10s | %-10s | %-8d |\n",
           arac->plaka, arac->aracTipi, oncelikMetni(arac->oncelik), arac->parkYeriNo);
}

void anaMenuGoster() {
    printf("\n=========================================\n");
    printf("   BMT210 AKILLI OTOPARK YONETIM SISTEMI\n");
    printf("=========================================\n");
    printf("1. Arac Ekle\n");
    printf("2. Arac Cikar\n");
    printf("3. Arac Ara\n");
    printf("4. Arac Guncelle\n");
    printf("5. Araclari Listele (Otopark Haritasi)\n");
    printf("6. Bekleme Kuyrugunu Goster\n");
    printf("7. Oncelikli Kuyrugu Goster\n");
    printf("8. BST Sirali Listele\n");
    printf("9. Otopark Kat Grafini Goster (BFS)\n");
    printf("10. Performans Testi Calistir\n");
    printf("11. Son Islemi Geri Al (Undo)\n");
    printf("12. Rapor Goster\n");
    printf("13. Rezervasyon Ekle\n");
    printf("14. Rezervasyonlari Listele\n");
    printf("15. Rezervasyon Sil\n");
    printf("16. Abone Ekle\n");
    printf("17. Islem Gecmisini Goster\n");
    printf("0. Cikis\n");
    printf("=========================================\n");
    printf("Seciminiz: ");
}

void aracGirisEkrani(Otopark* otopark) {
    Arac yeniArac = {0};
    int oncelikSecim;

    printf("\n--- ARAC GIRISI ---\n");
    printf("Plaka: ");
    scanf("%14s", yeniArac.plaka);

    if (!plakaGecerliMi(yeniArac.plaka)) {
        printf(">>> HATA! Gecersiz plaka formati.\n");
        return;
    }

    strcpy(yeniArac.aracTipi, "Standart");

    if (karmadaAra(&otopark->aboneHash, yeniArac.plaka) != NULL) {
        yeniArac.oncelik = ABONE;
        printf(">>> Bu plaka abone olarak kayitli. Oncelik otomatik Abone yapildi.\n");
    } else {
        printf("Oncelik Tipi (1:Acil, 2:Engelli, 3:VIP, 4:Normal): ");
        scanf("%d", &oncelikSecim);
        yeniArac.oncelik = (OncelikTipi)oncelikSecim;
    }

    int sonuc = aracGiris(otopark, yeniArac);
    if (sonuc == 1) {
        Arac* eklenenArac = karmadaAra(&otopark->aracHash, yeniArac.plaka);
        if (eklenenArac != NULL) {
            int katNo = otopark->parkYerleri[eklenenArac->parkYeriNo - 1].katNo;
            printf(">>> Basarili! Arac %d. kata yerlestirildi (%s).\n", katNo, katTuruMetni(katNo));
        } else {
            printf(">>> Basarili! Arac park edildi.\n");
        }
    }
    else if (sonuc == 2) printf(">>> Otopark DOLU! Arac Normal Bekleme Kuyruguna alindi.\n");
    else if (sonuc == 3) printf(">>> Otopark DOLU! Arac Oncelikli Bekleme Kuyruguna alindi.\n");
    else if (sonuc == -2) printf(">>> HATA! Bu plakali arac zaten otoparkta.\n");
    else printf(">>> Beklenmeyen bir hata olustu.\n");
}

void aboneEkleEkrani(Otopark* otopark) {
    Arac yeniAbone = {0};

    printf("\n--- ABONE EKLE ---\n");
    printf("Abone yapilacak plaka: ");
    scanf("%14s", yeniAbone.plaka);

    if (!plakaGecerliMi(yeniAbone.plaka)) {
        printf(">>> HATA! Gecersiz plaka formati.\n");
        return;
    }

    if (karmadaAra(&otopark->aboneHash, yeniAbone.plaka) != NULL) {
        printf(">>> HATA! Bu plaka zaten abone olarak kayitli.\n");
        return;
    }

    strcpy(yeniAbone.aracTipi, "Standart");
    yeniAbone.oncelik = ABONE;
    yeniAbone.girisZamani = 0;
    yeniAbone.parkYeriNo = 0;

    karmayaEkle(&otopark->aboneHash, yeniAbone);

    printf(">>> Abone kaydi basariyla eklendi. Bu arac giriste otomatik Abone olarak islenecek.\n");
}

void aracCikisEkrani(Otopark* otopark) {
    char plaka[15];
    printf("\n--- ARAC CIKISI ---\n");
    printf("Cikis yapacak aracin plakasi: ");
    scanf("%14s", plaka);

    int sonuc = aracCikis(otopark, plaka);
    if (sonuc == 1) printf(">>> Basarili! Arac otoparktan cikis yapti.\n");
    else if (sonuc == 2) printf(">>> Arac cikis yapti. Bosalan yere Oncelikli Kuyruktan yeni arac alindi.\n");
    else if (sonuc == 3) printf(">>> Arac cikis yapti. Bosalan yere Normal Kuyruktan yeni arac alindi.\n");
    else printf(">>> HATA! Plaka bulunamadi.\n");
}

void aracAramaEkrani(Otopark* otopark) {
    char plaka[15];
    printf("\n--- ARAC ARAMA ---\n");
    printf("Aranacak plaka: ");
    scanf("%14s", plaka);

    Arac* arac = karmadaAra(&otopark->aracHash, plaka);
    if (arac != NULL) {
        printf("\n>>> Arac Bulundu!\n");
        printf("--------------------------------------------------\n");
        printf("| Plaka      | Tip        | Oncelik    | Park Yeri|\n");
        printf("--------------------------------------------------\n");
        aracYazdir(arac);
        printf("--------------------------------------------------\n");
    } else {
        printf(">>> Arac bulunamadi.\n");
    }
}

void aracGuncelleEkrani(Otopark* otopark) {
    char plaka[15];
    int oncelikSecim;

    printf("\n--- ARAC GUNCELLE ---\n");
    printf("Guncellenecek plaka: ");
    scanf("%14s", plaka);

    printf("Yeni Oncelik Tipi (1:Acil, 2:Engelli, 3:VIP, 4:Normal): ");
    scanf("%d", &oncelikSecim);

    if (oncelikSecim < 1 || oncelikSecim > 4) {
        printf(">>> HATA! Gecersiz oncelik secimi.\n");
        return;
    }

    int sonuc = aracGuncelle(otopark, plaka, (OncelikTipi)oncelikSecim, "Standart");
    if (sonuc == 1) {
        Arac* guncelArac = karmadaAra(&otopark->aracHash, plaka);
        if (guncelArac != NULL) {
            int katNo = otopark->parkYerleri[guncelArac->parkYeriNo - 1].katNo;
            printf(">>> Guncelleme Basarili! Arac %d. kata tasindi (%s).\n", katNo, katTuruMetni(katNo));
        } else {
            printf(">>> Guncelleme Basarili!\n");
        }
    }
    else if (sonuc == -3) printf(">>> HATA! Yeni oncelik icin uygun katta bos yer yok. Guncelleme yapilmadi.\n");
    else printf(">>> Arac Bulunamadi!\n");
}

void parkYerleriEkrani(Otopark* otopark) {
    printf("\n--- OTOPARK DURUMU (%d/%d) ---\n", otopark->doluYerSayisi, otopark->toplamKapasite);
    for (int k = 1; k <= otopark->katGrafigi.katSayisi - 2; k++) { // Giris ve Cikis haric
        KatDugum* kat = katGetir(&otopark->katGrafigi, k);
        if (!kat) continue;

        printf("\n>>> KAT %d - %s (Dolu: %d/%d) <<<\n", kat->katNo, katTuruMetni(kat->katNo), kat->doluYerSayisi, kat->kapasite);
        for (int i = kat->baslangicIndex; i <= kat->bitisIndex; i++) {
            if (otopark->parkYerleri[i].durum == DOLU) {
                printf("[ YER %02d : %-10s ] ", otopark->parkYerleri[i].yerNo, otopark->parkYerleri[i].aracPlaka);
            } else {
                printf("[ YER %02d : BOS        ] ", otopark->parkYerleri[i].yerNo);
            }
            if ((i - kat->baslangicIndex + 1) % 5 == 0) printf("\n");
        }
    }
    printf("\n");
}

void beklemeKuyruklariEkrani(Otopark* otopark) {
    printf("\n--- BEKLEME KUYRUKLARI ---\n");
    printf("Normal Arac Kuyrugu Boyutu: %d\n", otopark->beklemeKuyrugu.boyut);
    for (int i = otopark->beklemeKuyrugu.on; i < otopark->beklemeKuyrugu.on + otopark->beklemeKuyrugu.boyut; i++) {
        int idx = i % MAX_KUYRUK_BOYUTU;
        printf("- %s (%s)\n", otopark->beklemeKuyrugu.elemanlar[idx].plaka, oncelikMetni(otopark->beklemeKuyrugu.elemanlar[idx].oncelik));
    }
}

void oncelikliKuyrukEkrani(Otopark* otopark) {
    printf("\n--- ONCELIKLI KUYRUK ---\n");
    printf("Oncelikli Arac Kuyrugu Boyutu: %d\n", otopark->oncelikliKuyruk.boyut);
    for (int i = 0; i < otopark->oncelikliKuyruk.boyut; i++) {
        printf("- %s (Oncelik: %s)\n", otopark->oncelikliKuyruk.elemanlar[i].plaka,
               oncelikMetni(otopark->oncelikliKuyruk.elemanlar[i].oncelik));
    }
}

void bstListelemeEkrani(Otopark* otopark) {
    printf("\n--- BST UZERINDEN SIRALI ARAC LISTESI ---\n");
    printf("--------------------------------------------------\n");
    printf("| Plaka      | Tip        | Oncelik    | Park Yeri|\n");
    printf("--------------------------------------------------\n");
    bstInOrderYazdir(otopark->aracBst);
    printf("--------------------------------------------------\n");
}

void katGrafiEkrani(Otopark* otopark) {
    printf("\n--- OTOPARK YOL GRAFI (BFS) ---\n");
    int ziyaretEdilenler[MAX_KAT] = {0};
    int kuyruk[MAX_KAT];
    int bas = 0, son = 0;

    kuyruk[son++] = 0; // 0. Düğüm: Giriş
    ziyaretEdilenler[0] = 1;

    while (bas < son) {
        int guncel = kuyruk[bas++];
        KatDugum* d = katGetir(&otopark->katGrafigi, guncel);
        if (!d) continue;

        if (d->katNo >= 1 && d->katNo <= 3)
            printf("[%s - %s] -> ", d->katAdi, katTuruMetni(d->katNo));
        else
            printf("[%s] -> ", d->katAdi);

        for (int i = 0; i < d->komsuSayisi; i++) {
            int komsuIndex = d->komsular[i]->katNo;
            if (!ziyaretEdilenler[komsuIndex]) {
                ziyaretEdilenler[komsuIndex] = 1;
                kuyruk[son++] = komsuIndex;
            }
        }
    }
    printf("SON\n");
}

void islemGecmisiEkrani(Otopark* otopark) {
    printf("\n--- SON ISLEMLER (YIGIN) ---\n");
    if (yiginBosMu(&otopark->islemGecmisi)) {
        printf("Gecmis islem bulunmuyor.\n");
        return;
    }
    for (int i = otopark->islemGecmisi.tepe; i >= 0; i--) {
        IslemKaydi kayit = otopark->islemGecmisi.elemanlar[i];
        const char* islemTipStr = "";
        if (kayit.islemTipi == ISLEM_GIRIS) islemTipStr = "GIRIS";
        else if (kayit.islemTipi == ISLEM_CIKIS) islemTipStr = "CIKIS";
        else if (kayit.islemTipi == ISLEM_GUNCELLEME) islemTipStr = "GUNCELLEME";

        printf("%d. [%s] Plaka: %s\n", kayit.islemId, islemTipStr, kayit.plaka);
    }
}

void raporGosterEkrani(Otopark* otopark) {
    printf("\n=========================================\n");
    printf("           OTOPARK RAPORU\n");
    printf("=========================================\n");
    printf(" Toplam Kapasite           : %d\n", otopark->toplamKapasite);
    printf(" Dolu Yer Sayisi           : %d\n", otopark->doluYerSayisi);
    printf(" Bos Yer Sayisi            : %d\n", otopark->toplamKapasite - otopark->doluYerSayisi);
    printf(" Bekleyen Normal Araclar   : %d\n", otopark->beklemeKuyrugu.boyut);
    printf(" Bekleyen Oncelikli Araclar: %d\n", otopark->oncelikliKuyruk.boyut);
    printf("\n --- GELIR DURUMU ---\n");
    printf(" Normal Araclar  : %6d TL\n", otopark->gelirNormal);
    printf(" Abone Araclar   : %6d TL\n", otopark->gelirAbone);
    printf(" VIP Araclar     : %6d TL\n", otopark->gelirVIP);
    printf(" Engelli / Acil  : %6d TL\n", otopark->gelirEngelli + otopark->gelirAcil);
    printf(" ------------------------\n");
    printf(" TOPLAM GELIR    : %6d TL\n", otopark->toplamKazanilanPara);
    printf("=========================================\n");
}

void rezervasyonEkleEkrani(Otopark* otopark) {
    Rezervasyon yeniRezervasyon = {0};
    int gun, ay, yil, saat, dakika;

    printf("\n--- REZERVASYON EKLE ---\n");

    printf("Plaka: ");
    scanf("%14s", yeniRezervasyon.plaka);

    if (!plakaGecerliMi(yeniRezervasyon.plaka)) {
        printf(">>> HATA! Gecersiz plaka formati.\n");
        return;
    }

    printf("Ad Soyad: ");
    getchar();
    fgets(yeniRezervasyon.adSoyad, sizeof(yeniRezervasyon.adSoyad), stdin);
    yeniRezervasyon.adSoyad[strcspn(yeniRezervasyon.adSoyad, "\n")] = '\0';

    printf("Telefon: ");
    scanf("%19s", yeniRezervasyon.telefon);

    printf("Rezerve edilecek park yeri no: ");
    scanf("%d", &yeniRezervasyon.parkYeriNo);

    printf("Rezervasyon tarihi (GG/AA/YYYY SS:DD): ");
    if (scanf("%d/%d/%d %d:%d", &gun, &ay, &yil, &saat, &dakika) != 5) {
        printf(">>> HATA! Tarih formati yanlis. Ornek: 08/05/2026 14:30\n");
        while (getchar() != '\n');
        return;
    }

    struct tm zaman = {0};
    zaman.tm_mday = gun;
    zaman.tm_mon = ay - 1;
    zaman.tm_year = yil - 1900;
    zaman.tm_hour = saat;
    zaman.tm_min = dakika;
    zaman.tm_sec = 0;
    zaman.tm_isdst = -1;

    yeniRezervasyon.rezervasyonZamani = mktime(&zaman);

    if (yeniRezervasyon.rezervasyonZamani == -1) {
        printf(">>> HATA! Gecersiz tarih girdiniz.\n");
        return;
    }

    if (difftime(yeniRezervasyon.rezervasyonZamani, time(NULL)) < 0) {
        printf(">>> HATA! Gecmis tarihli rezervasyon yapilamaz.\n");
        return;
    }

    int sonuc = rezervasyonEkle(otopark, yeniRezervasyon);

    if (sonuc == 1) printf(">>> Rezervasyon basariyla eklendi.\n");
    else if (sonuc == -1) printf(">>> HATA! Bu plakaya ait rezervasyon zaten var.\n");
    else if (sonuc == -2) printf(">>> HATA! Bu plakali arac zaten otoparkta.\n");
    else if (sonuc == -3) printf(">>> HATA! Gecersiz park yeri numarasi.\n");
    else if (sonuc == -4) printf(">>> HATA! Secilen park yeri dolu.\n");
    else if (sonuc == -5) printf(">>> HATA! Secilen park yeri zaten rezerve edilmis.\n");
    else printf(">>> Rezervasyon eklenirken hata olustu.\n");
}

void rezervasyonSilEkrani() {
    char plaka[15];

    printf("\n--- REZERVASYON SIL ---\n");
    printf("Silinecek rezervasyonun plakasi: ");
    scanf("%14s", plaka);

    if (rezervasyonSil(plaka)) printf(">>> Rezervasyon basariyla silindi.\n");
    else printf(">>> HATA! Bu plakaya ait rezervasyon bulunamadi.\n");
}

// ==========================================
// 10. ANA PROGRAM (MAIN)
// ==========================================
int main() {
    Otopark otopark;
    otoparkBaslat(&otopark, 30);
    sentetikVeriUret(&otopark);

    int secim;
    do {
        anaMenuGoster();
        if (scanf("%d", &secim) != 1) {
            while (getchar() != '\n');
            printf("Gecersiz giris, lutfen rakam girin.\n");
            continue;
        }

        switch (secim) {
            case 1: aracGirisEkrani(&otopark); break;
            case 2: aracCikisEkrani(&otopark); break;
            case 3: aracAramaEkrani(&otopark); break;
            case 4: aracGuncelleEkrani(&otopark); break;
            case 5: parkYerleriEkrani(&otopark); break;
            case 6: beklemeKuyruklariEkrani(&otopark); break;
            case 7: oncelikliKuyrukEkrani(&otopark); break;
            case 8: bstListelemeEkrani(&otopark); break;
            case 9: katGrafiEkrani(&otopark); break;
            case 10: {
                int kayit;
                printf("Test edilecek kayit sayisini girin (Orn: 100, 1000, 10000): ");
                scanf("%d", &kayit);
                performansTestiCalistir(kayit);
                break;
            }
            case 11: {
                int undoRes = sonIslemiGeriAl(&otopark);
                if (undoRes == 1) printf(">>> Geri Alma Basarili (Giris islemi iptal edildi).\n");
                else if (undoRes == 2) printf(">>> Geri Alma Basarili (Cikis islemi iptal edildi, arac geri dondu).\n");
                else if (undoRes == 3) printf(">>> Geri Alma Basarili (Guncelleme iptal edildi, eski haline dondu).\n");
                else printf(">>> Geri alinacak islem yok.\n");
                break;
            }
            case 12: raporGosterEkrani(&otopark); break;
            case 13: rezervasyonEkleEkrani(&otopark); break;
            case 14: rezervasyonlariYazdir(); break;
            case 15: rezervasyonSilEkrani(); break;
            case 16: aboneEkleEkrani(&otopark); break;
            case 17: islemGecmisiEkrani(&otopark); break;
            case 0: printf("Cikis yapiliyor...\n"); break;
            default: printf("Gecersiz secim!\n");
        }
    } while (secim != 0);

    otoparkTemizle(&otopark);
    return 0;
}
