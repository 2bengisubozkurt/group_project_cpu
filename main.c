/*
 * Algoritma ve Programlama - Grup Odevi
 * CPU Surec Zamanlayici Simulasyonu (FCFS, SJF, Round Robin)
 *
 * Kurallar: yalnizca stdio.h, struct yok, malloc/free yok.
 *
 * Global degiskenler (yalnizca Gantt semasi ve baglam degisimi icin):
 *   gProc[], gBas[], gSon[]  : Gantt bloklari (surec no, baslangic, bitis)
 *   gSay                     : Gantt'taki blok sayisi
 *   gSonSurec                : Gantt'a eklenen son SUREC blogunun numarasi
 *   gBaglam                  : baglam degisimi sayaci
 * Surec numaralari 1'den baslar; dizilerde indeks = numara - 1.
 * Gantt'ta bos blok icin surec numarasi 0 kullanilir.
 */
#include <stdio.h>

#define MAXP 10     /* en fazla surec sayisi */
#define MAXG 5000   /* en fazla Gantt blogu */

/* ---- Global degiskenler ---- */
int gProc[MAXG];
int gBas[MAXG];
int gSon[MAXG];
int gSay = 0;
int gSonSurec = 0;   /* 0 = henuz surec blogu yok */
int gBaglam = 0;

/* ===================================================================
 * ORTAK FONKSIYONLAR
 * =================================================================== */

/* Yazan: UYE 1
 * Her algoritmadan once global Gantt sayaclarini ve baglam degisimi
 * sayacini sifirlar. */
void sistemiSifirla(void)
{
    gSay = 0;
    gSonSurec = 0;
    gBaglam = 0;
}

/* Yazan: UYE 1
 * Gantt'a bir blok ekler. proc=0 ise BOS blogudur.
 * Surec blogu, bir onceki surec blogundan farkli bir sureceyse
 * baglam degisimi sayaci 1 artar (ilk surec ve BOS bloklari sayilmaz). */
void blokEkle(int proc, int bas, int son)
{
    if (gSay >= MAXG)
        return;
    gProc[gSay] = proc;
    gBas[gSay] = bas;
    gSon[gSay] = son;
    gSay++;

    if (proc > 0) {
        if (gSonSurec != 0 && gSonSurec != proc)
            gBaglam++;
        gSonSurec = proc;
    }
}

/* Yazan: UYE 1
 * Gantt semasini yazdirir: [P1 0-5] ve [BOS 18-20] bicimi,
 * satir basina en fazla 6 blok. */
void ganttYazdir(void)
{
    int i;
    printf("Gantt:\n");
    for (i = 0; i < gSay; i++) {
        if (gProc[i] == 0)
            printf("[BOS %d-%d]", gBas[i], gSon[i]);
        else
            printf("[P%d %d-%d]", gProc[i], gBas[i], gSon[i]);

        if ((i + 1) % 6 == 0 || i == gSay - 1)
            printf("\n");
        else
            printf(" ");
    }
}

/* Yazan: UYE 1
 * Her surec icin donus (bitis - gelis) ve bekleme (donus - CPU)
 * surelerini hesaplar. Diziler adresle gecer; tat[] ve bek[]
 * cagiranin dizilerinde doldurulur. */
void sureleriHesapla(int gelis[], int cpu[], int bitis[],
                     int tat[], int bek[], int n)
{
    int i;
    for (i = 0; i < n; i++) {
        tat[i] = bitis[i] - gelis[i];
        bek[i] = tat[i] - cpu[i];
    }
}

/* Yazan: UYE 1
 * Ortalama bekleme ve ortalama donus suresini hesaplar.
 * Iki sonuc dondurmek gerektiginden sonuclar pointer parametrelerle
 * (ortBek, ortTat) cagirana verilir; return tek deger tasiyabilir. */
void ortalamalar(int tat[], int bek[], int n, double *ortBek, double *ortTat)
{
    int i;
    int topBek = 0;
    int topTat = 0;
    for (i = 0; i < n; i++) {
        topBek += bek[i];
        topTat += tat[i];
    }
    *ortBek = (double)topBek / n;
    *ortTat = (double)topTat / n;
}

/* Yazan: UYE 1
 * Sonuc tablosunu surec numarasi sirasiyla yazdirir. */
void tabloYazdir(int gelis[], int cpu[], int bitis[],
                 int tat[], int bek[], int n)
{
    int i;
    printf("\nSurec  Gelis  CPU  Bitis  Donus  Bekleme\n");
    for (i = 0; i < n; i++) {
        printf("P%-5d %5d %4d %6d %6d %8d\n",
               i + 1, gelis[i], cpu[i], bitis[i], tat[i], bek[i]);
    }
}

/* Yazan: UYE 1
 * Bir algoritmanin tum ciktisini yazar: Gantt, tablo ve ozet.
 * Ortalama bekleme suresini *ortBekDisari ile cagirana geri verir. */
void raporYaz(const char ad[], int gelis[], int cpu[], int bitis[],
              int n, double *ortBekDisari)
{
    int tat[MAXP];
    int bek[MAXP];
    double ortBek;
    double ortTat;

    sureleriHesapla(gelis, cpu, bitis, tat, bek, n);
    ortalamalar(tat, bek, n, &ortBek, &ortTat);

    printf("\n==================== %s ====================\n", ad);
    ganttYazdir();
    tabloYazdir(gelis, cpu, bitis, tat, bek, n);
    printf("\nOrtalama bekleme suresi : %.2f\n", ortBek);
    printf("Ortalama donus suresi   : %.2f\n", ortTat);
    printf("Baglam degisimi sayisi  : %d\n", gBaglam);

    *ortBekDisari = ortBek;
}

/* ===================================================================
 * FCFS - Sorumlu: Nazlı ERKAN
 * =================================================================== */

/* Yazan: Nazlı ERKAN
 * Surecleri geliste (esitlikte kucuk numara) siralayan indeks dizisi
 * olusturur. Eklemeli siralama kararlidir: esit gelisli surecler
 * indeks sirasini (numara sirasini) korur. */
void gelisSirasiniBul(int gelis[], int n, int sira[])
{
    int i;
    int j;
    int anahtar;

    for (i = 0; i < n; i++)
        sira[i] = i;

    for (i = 1; i < n; i++) {
        anahtar = sira[i];
        j = i - 1;
        while (j >= 0 && gelis[sira[j]] > gelis[anahtar]) {
            sira[j + 1] = sira[j];
            j--;
        }
        sira[j + 1] = anahtar;
    }
}

/* Yazan: Nazlı ERKAN
 * FCFS: surecler gelis sirasiyla, kesintisiz calisir.
 * CPU bossa saat sonraki gelise ilerletilir ve BOS blogu eklenir.
 * Bitis zamanlari bitis[] dizisine yazilir. */
void fcfs(int gelis[], int cpu[], int bitis[], int n)
{
    int sira[MAXP];
    int k;
    int p;
    int saat = 0;

    gelisSirasiniBul(gelis, n, sira);

    for (k = 0; k < n; k++) {
        p = sira[k];
        if (saat < gelis[p]) {
            blokEkle(0, saat, gelis[p]);
            saat = gelis[p];
        }
        blokEkle(p + 1, saat, saat + cpu[p]);
        saat += cpu[p];
        bitis[p] = saat;
    }
}

/* ===================================================================
 * SJF (kesintisiz) - Sorumlu: Bengisu BOZKURT
 * =================================================================== */

/* Yazan: Bengisu BOZKURT
 * Gelmis ve bitmemis surecler arasindan CPU suresi en kisa olani secer.
 * Esitlikte gelisi erken olan, o da esitse numarasi kucuk olan secilir.
 * Uygun surec yoksa -1 dondurur. */
int sjfSec(int gelis[], int cpu[], int bitti[], int n, int saat)
{
    int i;
    int en = -1;

    for (i = 0; i < n; i++) {
        if (bitti[i] || gelis[i] > saat)
            continue;
        if (en == -1 || cpu[i] < cpu[en] ||
            (cpu[i] == cpu[en] && gelis[i] < gelis[en]))
            en = i;   /* tam esitlikte kucuk indeks zaten korunur */
    }
    return en;
}

/* Yazan: Bengisu BOZKURT
 * Bitmemis surecler arasindaki en erken gelis zamanini dondurur
 * (CPU bos kaldiginda saati ilerletmek icin). */
int enErkenGelis(int gelis[], int bitti[], int n)
{
    int i;
    int en = -1;

    for (i = 0; i < n; i++) {
        if (!bitti[i] && (en == -1 || gelis[i] < en))
            en = i;
    }
    return en;
}

/* Yazan: Bengisu BOZKURT
 * SJF (kesintisiz): CPU her bosaldiginda en kisa isi secer ve sonuna
 * kadar calistirir. Hic surec gelmemisse BOS blogu eklenir. */
void sjf(int gelis[], int cpu[], int bitis[], int n)
{
    int bitti[MAXP];
    int i;
    int kalan = n;
    int saat = 0;
    int p;
    int sonraki;

    for (i = 0; i < n; i++)
        bitti[i] = 0;

    while (kalan > 0) {
        p = sjfSec(gelis, cpu, bitti, n, saat);
        if (p == -1) {
            sonraki = enErkenGelis(gelis, bitti, n);
            blokEkle(0, saat, sonraki);
            saat = sonraki;
        } else {
            blokEkle(p + 1, saat, saat + cpu[p]);
            saat += cpu[p];
            bitis[p] = saat;
            bitti[p] = 1;
            kalan--;
        }
    }
}

/* ===================================================================
 * ROUND ROBIN - Sorumlu: Hatice Zerya POLAT
 * =================================================================== */

/* Yazan: Hatice Zerya POLAT
 * Round Robin: P1..Pn dairesel dolasilir. Sirasi gelen surec gelmis ve
 * bitmemisse en fazla q kadar calisir, degilse atlanir. Bir turda hic
 * surec calismadiysa saat bitmemis sureclerin en erken gelisine
 * ilerletilir (BOS blogu) ve yeni tur P1'den baslar.
 * kalan[] dizisi cpu[] kopyasidir; boylece cagiranin cpu[] dizisi
 * bozulmaz (diziler adresle gectigi icin kopya sarttir). */
void roundRobin(int gelis[], int cpu[], int bitis[], int n, int q)
{
    int kalan[MAXP];
    int bitti[MAXP];
    int i;
    int bitenSay = 0;
    int saat = 0;
    int calisti;
    int sure;
    int sonraki;

    for (i = 0; i < n; i++) {
        kalan[i] = cpu[i];
        bitti[i] = 0;
    }

    while (bitenSay < n) {
        calisti = 0;
        for (i = 0; i < n; i++) {
            if (bitti[i] || gelis[i] > saat)
                continue;
            sure = (kalan[i] < q) ? kalan[i] : q;
            blokEkle(i + 1, saat, saat + sure);
            saat += sure;
            kalan[i] -= sure;
            calisti = 1;
            if (kalan[i] == 0) {
                bitti[i] = 1;
                bitis[i] = saat;
                bitenSay++;
            }
        }
        if (!calisti) {
            sonraki = enErkenGelis(gelis, bitti, n);
            blokEkle(0, saat, sonraki);
            saat = sonraki;
        }
    }
}

/* ===================================================================
 * GIRDI VE KARSILASTIRMA
 * =================================================================== */

/* Yazan: UYE 1 (ortak bolum)
 * Surec sayisini, her surecin gelis ve CPU suresini ve zaman dilimini
 * okur. Gecersiz girdide 0 dondurur, basarida 1. */
int girdiOku(int gelis[], int cpu[], int *n, int *q)
{
    int i;

    printf("Surec sayisi (1-%d): ", MAXP);
    if (scanf("%d", n) != 1 || *n < 1 || *n > MAXP) {
        printf("Gecersiz surec sayisi.\n");
        return 0;
    }
    for (i = 0; i < *n; i++) {
        printf("P%d icin gelis zamani ve CPU suresi: ", i + 1);
        if (scanf("%d %d", &gelis[i], &cpu[i]) != 2 ||
            gelis[i] < 0 || cpu[i] < 1) {
            printf("Gecersiz deger.\n");
            return 0;
        }
    }
    printf("Zaman dilimi (quantum): ");
    if (scanf("%d", q) != 1 || *q < 1) {
        printf("Gecersiz zaman dilimi.\n");
        return 0;
    }
    return 1;
}

/* Yazan: UYE 1 (ortak bolum)
 * Uc algoritmanin ortalama bekleme surelerini yan yana yazar ve en
 * dusuk olani belirtir. Esitlikte FCFS, SJF, Round Robin sirasiyla
 * ilk olan secilir (yalniz kesin kucuk olan yerini degistirir). */
void karsilastir(double ort[])
{
    const char *ad[3] = {"FCFS", "SJF", "Round Robin"};
    int i;
    int en = 0;

    printf("\n==================== KARSILASTIRMA ====================\n");
    printf("Ortalama bekleme sureleri:\n");
    for (i = 0; i < 3; i++) {
        printf("  %-12s : %.2f\n", ad[i], ort[i]);
        if (ort[i] < ort[en])
            en = i;
    }
    printf("En dusuk ortalama bekleme: %s (%.2f)\n", ad[en], ort[en]);
}

/* Yazan: UYE 1, UYE 2, UYE 3 (birlikte)
 * Veriyi bir kez okur, ayni veriyle uc algoritmayi sirayla calistirir
 * ve sonunda karsilastirir. */
int main(void)
{
    int gelis[MAXP];
    int cpu[MAXP];
    int bitis[MAXP];
    double ort[3];
    int n;
    int q;

    if (!girdiOku(gelis, cpu, &n, &q))
        return 1;

    sistemiSifirla();
    fcfs(gelis, cpu, bitis, n);
    raporYaz("FCFS", gelis, cpu, bitis, n, &ort[0]);

    sistemiSifirla();
    sjf(gelis, cpu, bitis, n);
    raporYaz("SJF", gelis, cpu, bitis, n, &ort[1]);

    sistemiSifirla();
    roundRobin(gelis, cpu, bitis, n, q);
    raporYaz("Round Robin", gelis, cpu, bitis, n, &ort[2]);

    karsilastir(ort);

    getchar();   /* scanf'ten kalan satir sonunu tuketir */
    getchar();   /* Enter'a basilana kadar pencereyi acik tutar */
    return 0;
}