#ifndef AKILLI_OTOPARK_H
#define AKILLI_OTOPARK_H

#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// ==========================================
// MODELLER VE TEMEL VERİ YAPILARI
// ==========================================

typedef enum { 
    ACIL = 1, 
    ENGELLI = 2, 
    VIP = 3, 
    NORMAL = 4,
    ABONE = 5
} OncelikTipi;

typedef enum { 
    BOS = 0, 
    DOLU = 1, 
    REZERVE = 2 
} ParkDurumu;

typedef struct {
    char plaka[15];
    char aracTipi[20];
    time_t girisZamani;
    OncelikTipi oncelik;
    int parkYeriNo;
} Arac;

typedef struct {
    int yerNo;
    int katNo;
    ParkDurumu durum;
    char aracPlaka[15];
} ParkYeri;

typedef enum {
    ISLEM_GIRIS = 1,
    ISLEM_CIKIS = 2,
    ISLEM_GUNCELLEME = 3
} IslemTuru;

typedef struct {
    int islemId;
    IslemTuru islemTipi;
    char plaka[15];
    time_t zaman;
    Arac yedekArac;
    int ucret;
} IslemKaydi;

// 1. BAĞIL LİSTE (Aktif Araçlar)
typedef struct BagilDugum {
    Arac veri;
    struct BagilDugum* sonraki;
} BagilDugum;

// 2. YIĞIN (STACK) - İşlem Geçmişi
#define MAX_YIGIN_BOYUTU 100
typedef struct {
    IslemKaydi elemanlar[MAX_YIGIN_BOYUTU];
    int tepe;
} Yigin;

// 3. KUYRUK (QUEUE) - Bekleme
#define MAX_KUYRUK_BOYUTU 50
typedef struct {
    Arac elemanlar[MAX_KUYRUK_BOYUTU];
    int on;
    int arka;
    int boyut;
} Kuyruk;

// 4. ÖNCELİKLİ KUYRUK (MIN-HEAP)
#define MAX_OK_BOYUTU 50
typedef struct {
    Arac elemanlar[MAX_OK_BOYUTU];
    int boyut;
} OncelikliKuyruk;

// 5. KARMA TABLO (HASH TABLE)
#define KARMA_TABLO_BOYUTU 100
typedef struct KarmaDugum {
    Arac veri;
    struct KarmaDugum* sonraki;
} KarmaDugum;

typedef struct {
    KarmaDugum* sepetler[KARMA_TABLO_BOYUTU];
} KarmaTablo;

// 6. ÇİZGE (GRAPH) - Kat Yönetimi
#define MAX_KAT 10
typedef struct KatDugum {
    int katNo;          // 0: Giriş, 1: Kat1, 2: Kat2, 3: Kat3, 4: Çıkış vb.
    char katAdi[20];
    int kapasite;       
    int doluYerSayisi;
    int baslangicIndex; 
    int bitisIndex;     
    struct KatDugum* komsular[MAX_KAT];
    int komsuSayisi;
} KatDugum;

typedef struct {
    KatDugum katlar[MAX_KAT];
    int katSayisi;
} KatCizge;

// 7. BST (BINARY SEARCH TREE)
typedef struct BstDugum {
    Arac veri;
    struct BstDugum* sol;
    struct BstDugum* sag;
} BstDugum;

// 8. OTOPARK ANA YAPI VE İŞ MANTIĞI
typedef struct {
    int toplamKapasite;
    int doluYerSayisi;
    ParkYeri* parkYerleri;
    
    KatCizge katGrafigi;
    KarmaTablo aracHash;
    BagilDugum* aktifAraclarList;
    BstDugum* aracBst; // Eklendi: BST
    Kuyruk beklemeKuyrugu;
    OncelikliKuyruk oncelikliKuyruk;
    Yigin islemGecmisi;
    
    int islemSayaci;
    int toplamKazanilanPara;
    int gelirNormal;
    int gelirAbone;
    int gelirEngelli;
    int gelirVIP;
    int gelirAcil;
    
    KarmaTablo aboneHash;
} Otopark;

// Fonksiyon prototipleri
void karmayaEkle(KarmaTablo* kt, Arac arac);
Arac* karmadaAra(KarmaTablo* kt, const char* plaka);

#endif
