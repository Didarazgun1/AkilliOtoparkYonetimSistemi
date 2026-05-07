#include "performance_test.h"

void performansTestiCalistir(int kayitSayisi) {
    printf("\n--- PERFORMANS TESTI (%d KAYIT) ---\n", kayitSayisi);
    
    // Test için geçici yapılar oluştur
    KarmaTablo testHash;
    BagilDugum* testList = NULL;
    
    // Hash tablosunu başlat
    for (int i = 0; i < KARMA_TABLO_BOYUTU; i++) {
        testHash.sepetler[i] = NULL;
    }
    
    printf("Veriler uretiliyor ve yapilara ekleniyor...\n");
    const char* harfler = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    
    char arananPlaka[15] = "";
    
    for (int i = 0; i < kayitSayisi; i++) {
        Arac rastgeleArac = {0};
        
        int ilKodu = (rand() % 81) + 1;
        char h1 = harfler[rand() % 26];
        char h2 = harfler[rand() % 26];
        char h3 = harfler[rand() % 26];
        int num = (rand() % 900) + 100;
        
        sprintf(rastgeleArac.plaka, "%02d%c%c%c%d", ilKodu, h1, h2, h3, num);
        
        if (i == kayitSayisi / 2) { // Ortanca elemanı aramak için kaydet
            strcpy(arananPlaka, rastgeleArac.plaka);
        }
        
        // Hash Table'a ekle
        karmayaEkle(&testHash, rastgeleArac);
        
        // Linked List'e ekle (başa ekleme daha hızlıdır ama sona ekle de kullanılabilir)
        BagilDugum* yeniDugum = (BagilDugum*)malloc(sizeof(BagilDugum));
        yeniDugum->veri = rastgeleArac;
        yeniDugum->sonraki = testList;
        testList = yeniDugum;
    }
    
    if (kayitSayisi > 0 && strlen(arananPlaka) == 0) {
        strcpy(arananPlaka, testList->veri.plaka); // Fallback
    }
    
    int aramaSayisi = 10000; // Anlamlı bir süre elde etmek için döngü sayısı
    
    clock_t baslangic, bitis;
    double sureHash, sureBagilListe;
    
    printf("1. Bagil Liste (Linked List) Uzerinde Arama Testi...\n");
    baslangic = clock();
    for (int i = 0; i < aramaSayisi; i++) {
        BagilDugum* temp = testList;
        while (temp) {
            if (strcmp(temp->veri.plaka, arananPlaka) == 0) break;
            temp = temp->sonraki;
        }
    }
    bitis = clock();
    sureBagilListe = ((double)(bitis - baslangic)) / CLOCKS_PER_SEC;
    
    printf("2. Karma Tablo (Hash Table) Uzerinde Arama Testi...\n");
    baslangic = clock();
    for (int i = 0; i < aramaSayisi; i++) {
        karmadaAra(&testHash, arananPlaka);
    }
    bitis = clock();
    sureHash = ((double)(bitis - baslangic)) / CLOCKS_PER_SEC;
    
    // Sonuç Tablosu
    printf("\n");
    printf("+----------------------+-------------------+\n");
    printf("| Veri Yapisi          | Sure (saniye)     |\n");
    printf("+----------------------+-------------------+\n");
    printf("| Bagil Liste          | %-17.6f |\n", sureBagilListe);
    printf("| Karma Tablo          | %-17.6f |\n", sureHash);
    printf("+----------------------+-------------------+\n");
    
    if (sureHash < sureBagilListe) {
        printf("\nSonuc: Karma Tablo, Bagil Liste'ye gore %.2f kat daha hizli!\n", 
               sureBagilListe / (sureHash == 0 ? 0.000001 : sureHash));
    }
    
    // Belleği temizle
    BagilDugum* mevcut = testList;
    while (mevcut != NULL) {
        BagilDugum* sil = mevcut;
        mevcut = mevcut->sonraki;
        free(sil);
    }
    
    for (int i = 0; i < KARMA_TABLO_BOYUTU; i++) {
        KarmaDugum* mh = testHash.sepetler[i];
        while (mh != NULL) {
            KarmaDugum* sil = mh;
            mh = mh->sonraki;
            free(sil);
        }
    }
}
