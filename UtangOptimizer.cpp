#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <chrono>
#include <iomanip>
#include <string>
#include <numeric>
#include <cmath>

using namespace std;

//  STRUKTUR DATA
struct Utang {
    string namaUtang;
    double pokokUtang;      // pokok utang (Rp)
    double sukuBunga;       // suku bunga bulanan (%)
    int jatuhTempo;         // jatuh tempo (bulan)
    double cicilanMinimum;  // cicilan minimum per bulan
};

struct HasilAlgoritma {
    double totalBunga;
    int durasiPelunasan;    // bulan
    double waktuKomputasiMs;
};


//  UTILITY
void tampilkanDaftarUtang(const vector<Utang>& daftarUtang) {
    cout << "\n+--------------------+------------+--------+----------+------------+\n";
    cout << "| Nama Utang         | Pokok (Rp) | Bunga  | JT (bln) | Min/bln    |\n";
    cout << "+--------------------+------------+--------+----------+------------+\n";
    for (const auto& u : daftarUtang) {
        cout << "| " << left << setw(18) << u.namaUtang
             << " | " << right << setw(10) << fixed << setprecision(0) << u.pokokUtang
             << " | " << setw(5) << setprecision(1) << u.sukuBunga << "% "
             << " | " << setw(8) << u.jatuhTempo
             << " | " << setw(10) << setprecision(0) << u.cicilanMinimum
             << " |\n";
    }
    cout << "+--------------------+------------+--------+----------+------------+\n";
}

void tampilkanHasil(const string& labelAlgoritma, const HasilAlgoritma& hasil) {
    cout << fixed << setprecision(2);
    cout << "\n[" << labelAlgoritma << "]\n";
    cout << "  Total Bunga      : Rp " << setprecision(0) << hasil.totalBunga << "\n";
    cout << "  Durasi Pelunasan : " << hasil.durasiPelunasan << " bulan\n";
    cout << "  Waktu Komputasi  : " << setprecision(3) << hasil.waktuKomputasiMs << " ms\n";
}


//  ALGORITMA 1: GREEDY
//  Prioritas utang dengan suku bunga tertinggi terlebih dahulu
HasilAlgoritma algoritmGreedy(vector<Utang> daftarUtang, double anggaranBulanan) {
    auto waktuMulai = chrono::high_resolution_clock::now();

    int jumlahUtang = daftarUtang.size();
    double totalBunga = 0.0;
    int bulanBerjalan = 0;

    vector<double> sisaUtang(jumlahUtang);
    for (int i = 0; i < jumlahUtang; i++)
        sisaUtang[i] = daftarUtang[i].pokokUtang;

    // Buat indeks terurut berdasarkan bunga tertinggi
    vector<int> urutanBunga(jumlahUtang);
    iota(urutanBunga.begin(), urutanBunga.end(), 0);
    sort(urutanBunga.begin(), urutanBunga.end(), [&](int a, int b) {
        return daftarUtang[a].sukuBunga > daftarUtang[b].sukuBunga;
    });

    while (true) {
        // Cek apakah semua utang sudah lunas
        bool semuaLunas = true;
        for (double sisa : sisaUtang)
            if (sisa > 0.0) { semuaLunas = false; break; }
        if (semuaLunas) break;

        bulanBerjalan++;

        // Tambah bunga pada semua utang aktif
        for (int i = 0; i < jumlahUtang; i++) {
            if (sisaUtang[i] > 0.0) {
                double bungaBulanIni = sisaUtang[i] * (daftarUtang[i].sukuBunga / 100.0);
                totalBunga += bungaBulanIni;
                sisaUtang[i] += bungaBulanIni;
            }
        }

        // Bayar cicilan minimum semua utang aktif terlebih dahulu
        double anggaranSisa = anggaranBulanan;
        for (int i = 0; i < jumlahUtang; i++) {
            if (sisaUtang[i] > 0.0) {
                double bayar = min(daftarUtang[i].cicilanMinimum, sisaUtang[i]);
                sisaUtang[i] -= bayar;
                anggaranSisa -= bayar;
            }
        }

        // Sisa anggaran dialokasikan ke utang dengan bunga tertinggi 
        for (int idx : urutanBunga) {
            if (anggaranSisa <= 0.0) break;
            if (sisaUtang[idx] > 0.0) {
                double bayarTambahan = min(anggaranSisa, sisaUtang[idx]);
                sisaUtang[idx] -= bayarTambahan;
                anggaranSisa -= bayarTambahan;
            }
        }
        if (bulanBerjalan > 1000) break; // pengaman infinite loop
    }

    auto waktuSelesai = chrono::high_resolution_clock::now();
    double ms = chrono::duration<double, milli>(waktuSelesai - waktuMulai).count();

    return { totalBunga, bulanBerjalan, ms };
}


//  ALGORITMA 2: DYNAMIC PROGRAMMING
//  Pendekatan: Dynamic programming alokasi anggaran per bulan menggunakan
//  tabel Knapsack 1-D untuk memaksimalkan penghematan bunga.
//  State: dp[unit] = total penghematan bunga maksimum jika
//         dialokasikan sejumlah `unit` unit anggaran (@ Rp 10.000)
//         pada utang-utang yang masih aktif bulan ini.
//  Transisi: untuk setiap utang i,alokasikan k unit
//            ke utang i, hitung penghematan bunga bulan depan,
//            update dp[] dari kanan ke kiri (0/1-knapsack style).
//
//  Setelah tabel dp[] terisi, telusuri balik untuk menentukan
//  berapa unit dialokasikan ke masing-masing utang, lalu
//  terapkan pembayaran tersebut ke sisaUtang[].

HasilAlgoritma algoritmDP(vector<Utang> daftarUtang, double anggaranBulanan) {
    auto waktuMulai = chrono::high_resolution_clock::now();

    int jumlahUtang = daftarUtang.size();
    double totalBunga = 0.0;
    int bulanBerjalan = 0;

    const int satuanUnit = 10000; 

    vector<double> sisaUtang(jumlahUtang);
    for (int i = 0; i < jumlahUtang; i++)
        sisaUtang[i] = daftarUtang[i].pokokUtang;

    while (true) {
        // Cek apakah semua utang sudah lunas
        bool semuaLunas = true;
        for (double sisa : sisaUtang)
            if (sisa > 0.0) { semuaLunas = false; break; }
        if (semuaLunas) break;

        bulanBerjalan++;

        // Tambah bunga pada semua utang aktif
        for (int i = 0; i < jumlahUtang; i++) {
            if (sisaUtang[i] > 0.0) {
                double bungaBulanIni = sisaUtang[i] * (daftarUtang[i].sukuBunga / 100.0);
                totalBunga += bungaBulanIni;
                sisaUtang[i] += bungaBulanIni;
            }
        }

        // Bayar cicilan minimum semua utang aktif terlebih dahulu
        vector<double> pembayaran(jumlahUtang, 0.0);
        double anggaranSisa = anggaranBulanan;
        for (int i = 0; i < jumlahUtang; i++) {
            if (sisaUtang[i] > 0.0) {
                double bayarMin = min(daftarUtang[i].cicilanMinimum, sisaUtang[i]);
                pembayaran[i] = bayarMin;
                anggaranSisa -= bayarMin;
            }
        }

        // DP Knapsack: alokasikan sisa anggaran untuk memaksimalkan
        // penghematan bunga bulan depan
        int totalUnit = max(0, (int)(anggaranSisa / satuanUnit));

        // dp[u] = penghematan bunga maksimum dengan u unit anggaran sisa
        vector<double> dp(totalUnit + 1, 0.0);
        // pilihanUnit[u][i] = berapa unit dialokasikan ke utang i pada state dp[u]
        // Kita simpan rekonstruksi dengan tabel alokasi per utang
        vector<vector<int>> tabelAlokasi(totalUnit + 1, vector<int>(jumlahUtang, 0));
        for (int i = 0; i < jumlahUtang; i++) {
            double kapasitasUtang = sisaUtang[i] - pembayaran[i];
            if (kapasitasUtang <= 0.0) continue;

            int unitMaksUtang = min(totalUnit, (int)(kapasitasUtang / satuanUnit) + 1);
            // 0/1-knapsack: iterasi dari kanan ke kiri untuk menghindari penggunaan ganda
            for (int u = totalUnit; u >= 1; u--) {
                for (int k = 1; k <= min(u, unitMaksUtang); k++) {
                    double jumlahDibayar = min((double)(k * satuanUnit), kapasitasUtang);
                    // Penghematan bunga = bunga yang tidak perlu dibayar bulan depan
                    double penghematanBunga = jumlahDibayar * (daftarUtang[i].sukuBunga / 100.0);
                    if (dp[u - k] + penghematanBunga > dp[u]) {
                        dp[u] = dp[u - k] + penghematanBunga;
                        // Salin pilihan sebelumnya, lalu set utang i = k unit
                        tabelAlokasi[u] = tabelAlokasi[u - k];
                        tabelAlokasi[u][i] = k;
                    }
                }
            }
        }

        // Terapkan alokasi optimal dari tabel DP
        int unitOptimal = totalUnit; // pakai semua unit yang tersedia
        for (int i = 0; i < jumlahUtang; i++) {
            double kapasitasUtang = sisaUtang[i] - pembayaran[i];
            if (kapasitasUtang <= 0.0) continue;
            double bayarTambahan = min((double)(tabelAlokasi[unitOptimal][i] * satuanUnit), kapasitasUtang);
            pembayaran[i] += bayarTambahan;
        }

        // Kurangi sisa utang dengan total pembayaran bulan ini
        for (int i = 0; i < jumlahUtang; i++)
            sisaUtang[i] -= pembayaran[i];

        if (bulanBerjalan > 1000){
            break;
        }
    }

    auto waktuSelesai = chrono::high_resolution_clock::now();
    double ms = chrono::duration<double, milli>(waktuSelesai - waktuMulai).count();

    return { totalBunga, bulanBerjalan, ms };
}


//  ALGORITMA 3: MONTE CARLO SIMULATION
//  Simulasi N iterasi dengan anggaran bervariasi (distribusi normal)
//  Menggunakan strategi Greedy sebagai baseline tiap iterasi

struct HasilMonteCarlo {
    double rataRataBunga;
    double stdDevBunga;
    double minBunga;
    double maxBunga;
    double persentil5Bunga;   // skenario buruk
    double persentil95Bunga;  // skenario baik
    double probabilitasGagalBayar; // dalam persen
    double rataRataDurasi;
    double waktuKomputasiMs;
};

HasilMonteCarlo algoritmMonteCarlo(
    vector<Utang> daftarUtang,
    double rataRataAnggaran,
    double stdDevAnggaran,
    int jumlahIterasi = 10000
) {
    auto waktuMulai = chrono::high_resolution_clock::now();

    int jumlahUtang = daftarUtang.size();
    mt19937 generatorAcak(42); // seed tetap untuk reproduktibilitas
    normal_distribution<double> distribusiAnggaran(rataRataAnggaran, stdDevAnggaran);

    // Buat urutan bunga tertinggi sekali saja
    vector<int> urutanBunga(jumlahUtang);
    iota(urutanBunga.begin(), urutanBunga.end(), 0);
    sort(urutanBunga.begin(), urutanBunga.end(), [&](int a, int b) {
        return daftarUtang[a].sukuBunga > daftarUtang[b].sukuBunga;
    });

    vector<double> hasilTotalBunga;
    hasilTotalBunga.reserve(jumlahIterasi);
    vector<int> hasilDurasi;
    hasilDurasi.reserve(jumlahIterasi);
    int jumlahGagalBayar = 0;

    for (int iterasi = 0; iterasi < jumlahIterasi; iterasi++) {
        vector<double> sisaUtang(jumlahUtang);
        for (int i = 0; i < jumlahUtang; i++)
            sisaUtang[i] = daftarUtang[i].pokokUtang;
        double totalBungaIterasi = 0.0;
        int bulanBerjalan = 0;
        bool gagalBayar = false;

        while (true) {
            bool semuaLunas = true;
            for (double sisa : sisaUtang)
                if (sisa > 0.0) { semuaLunas = false; break; }
            if (semuaLunas) break;

            bulanBerjalan++;

            // Sampling anggaran bulan ini dari distribusi normal
            double anggaranBulanIni = max(0.0, distribusiAnggaran(generatorAcak));

            // Tambah bunga pada semua utang aktif
            for (int i = 0; i < jumlahUtang; i++) {
                if (sisaUtang[i] > 0.0) {
                    double bungaBulanIni = sisaUtang[i] * (daftarUtang[i].sukuBunga / 100.0);
                    totalBungaIterasi += bungaBulanIni;
                    sisaUtang[i] += bungaBulanIni;
                }
            }

            // Hitung total cicilan minimum yang dibutuhkan
            double totalCicilanMinimum = 0.0;
            for (int i = 0; i < jumlahUtang; i++)
                if (sisaUtang[i] > 0.0)
                    totalCicilanMinimum += min(daftarUtang[i].cicilanMinimum, sisaUtang[i]);

            // Cek apakah anggaran cukup untuk cicilan minimum
            if (anggaranBulanIni < totalCicilanMinimum) {
                gagalBayar = true;
                // Tetap bayar semampunya (minimal 50% dari kewajiban)
                anggaranBulanIni = max(anggaranBulanIni, totalCicilanMinimum * 0.5);
            }

            // Greedy: bayar minimum dulu, sisa ke utang bunga tertinggi
            double anggaranSisa = anggaranBulanIni;
            for (int i = 0; i < jumlahUtang; i++) {
                if (sisaUtang[i] > 0.0) {
                    double bayarMin = min(daftarUtang[i].cicilanMinimum, sisaUtang[i]);
                    sisaUtang[i] -= bayarMin;
                    anggaranSisa -= bayarMin;
                }
            }
            for (int idx : urutanBunga) {
                if (anggaranSisa <= 0.0) break;
                if (sisaUtang[idx] > 0.0) {
                    double bayarTambahan = min(anggaranSisa, sisaUtang[idx]);
                    sisaUtang[idx] -= bayarTambahan;
                    anggaranSisa -= bayarTambahan;
                }
            }

            if (bulanBerjalan > 500) break; 
        }

        hasilTotalBunga.push_back(totalBungaIterasi);
        hasilDurasi.push_back(bulanBerjalan);
        if (gagalBayar) jumlahGagalBayar++;
    }

    // Hitung statistik
    sort(hasilTotalBunga.begin(), hasilTotalBunga.end());

    double jumlahBunga = accumulate(hasilTotalBunga.begin(), hasilTotalBunga.end(), 0.0);
    double rataRataBunga = jumlahBunga / jumlahIterasi;

    double variansi = 0.0;
    for (double x : hasilTotalBunga)
        variansi += (x - rataRataBunga) * (x - rataRataBunga);
    variansi /= jumlahIterasi;
    double stdDevBunga = sqrt(variansi);

    double jumlahDurasi = accumulate(hasilDurasi.begin(), hasilDurasi.end(), 0.0);
    double rataRataDurasi = jumlahDurasi / jumlahIterasi;

    int indeksP5  = (int)(0.05 * jumlahIterasi);
    int indeksP95 = (int)(0.95 * jumlahIterasi);

    auto waktuSelesai = chrono::high_resolution_clock::now();
    double ms = chrono::duration<double, milli>(waktuSelesai - waktuMulai).count();

    return {
        rataRataBunga,
        stdDevBunga,
        hasilTotalBunga.front(),
        hasilTotalBunga.back(),
        hasilTotalBunga[indeksP5],
        hasilTotalBunga[indeksP95],
        (double)jumlahGagalBayar / jumlahIterasi * 100.0,
        rataRataDurasi,
        ms
    };
}

void tampilkanHasilMonteCarlo(const HasilMonteCarlo& hasil) {
    cout << fixed << setprecision(0);
    cout << "\n[Monte Carlo Simulation - 10.000 iterasi]\n";
    cout << "  Rata-rata Total Bunga   : Rp " << hasil.rataRataBunga << "\n";
    cout << "  Standar Deviasi         : Rp " << hasil.stdDevBunga << "\n";
    cout << "  Minimum                 : Rp " << hasil.minBunga << "\n";
    cout << "  Maksimum                : Rp " << hasil.maxBunga << "\n";
    cout << "  Persentil  5% (terburuk): Rp " << hasil.persentil5Bunga << "\n";
    cout << "  Persentil 95% (terbaik) : Rp " << hasil.persentil95Bunga << "\n";
    cout << fixed << setprecision(2);
    cout << "  Probabilitas Gagal Bayar: " << hasil.probabilitasGagalBayar << "%\n";
    cout << "  Rata-rata Durasi        : " << fixed << setprecision(1) << hasil.rataRataDurasi << " bulan\n";
    cout << "  Waktu Komputasi         : " << fixed << setprecision(3) << hasil.waktuKomputasiMs << " ms\n";
}


//  MAIN


int main() {
    cout << "============================================================\n";
    cout << "  OPTIMASI PENGELOLAAN UTANG MAHASISWA\n";
    cout << "  Greedy vs Dynamic Programming vs Monte Carlo\n";
    cout << "============================================================\n";

    // SKENARIO 1: 3 Utang Sederhana 
    cout << "\n\n=== SKENARIO 1: 3 Utang, Bunga 1-2% ===\n";
    vector<Utang> skenario1 = {
        {"Pinjaman teman",  1200000, 2.0, 6,  100000},
        {"Cicilan HP",       800000, 1.5, 12,  50000},
        {"Uang kos",         500000, 1.0, 4,  100000},
    };
    double anggaranSkenario1 = 500000;
    cout << "Anggaran per bulan: Rp " << fixed << setprecision(0) << anggaranSkenario1 << "\n";
    tampilkanDaftarUtang(skenario1);

    HasilAlgoritma hasilGreedy1  = algoritmGreedy(skenario1, anggaranSkenario1);
    HasilAlgoritma hasilDP1      = algoritmDP(skenario1, anggaranSkenario1);
    tampilkanHasil("Greedy - Skenario 1", hasilGreedy1);
    tampilkanHasil("Dynamic Programming - Skenario 1", hasilDP1);

    // SKENARIO 2: 5 Utang 
    cout << "\n\n=== SKENARIO 2: 5 Utang, Bunga 1-4% ===\n";
    vector<Utang> skenario2 = {
        {"Pinjaman teman",  1200000, 4.0, 6,  100000},
        {"Cicilan HP",       800000, 2.5, 12,  50000},
        {"Beasiswa balik", 2000000, 1.5, 18,  80000},
        {"Pinjaman kos",    500000, 3.5, 4,  100000},
        {"Cicilan laptop", 1500000, 2.0, 24,  60000},
    };
    double anggaranSkenario2 = 750000;
    cout << "Anggaran per bulan: Rp " << fixed << setprecision(0) << anggaranSkenario2 << "\n";
    tampilkanDaftarUtang(skenario2);

    HasilAlgoritma hasilGreedy2  = algoritmGreedy(skenario2, anggaranSkenario2);
    HasilAlgoritma hasilDP2      = algoritmDP(skenario2, anggaranSkenario2);
    tampilkanHasil("Greedy - Skenario 2", hasilGreedy2);
    tampilkanHasil("Dynamic Programming - Skenario 2", hasilDP2);

    // SKENARIO 3: Monte Carlo 
    cout << "\n\n=== SKENARIO 3: 6 Utang + Ketidakpastian Anggaran ===\n";
    vector<Utang> skenario3 = {
        {"Pinjaman teman",  1200000, 4.0, 6,  100000},
        {"Cicilan HP",       800000, 2.5, 12,  50000},
        {"Beasiswa balik", 2000000, 1.5, 18,  80000},
        {"Pinjaman kos",    500000, 3.5, 4,  100000},
        {"Cicilan laptop", 1500000, 2.0, 24,  60000},
        {"Pinjaman online",  600000, 5.0, 3,  150000},
    };
    double rataRataAnggaran = 750000;
    double stdDevAnggaran   = 100000;
    cout << "Anggaran: N(mean=Rp " << fixed << setprecision(0)
         << rataRataAnggaran << ", std=Rp " << stdDevAnggaran << ")\n";
    tampilkanDaftarUtang(skenario3);

    HasilMonteCarlo hasilMC = algoritmMonteCarlo(skenario3, rataRataAnggaran, stdDevAnggaran, 10000);
    tampilkanHasilMonteCarlo(hasilMC);

    // ringkasan perbandingan
    cout << "\n\n============================================================\n";
    cout << "  RINGKASAN PERBANDINGAN\n";
    cout << "============================================================\n";
    cout << fixed << setprecision(0);

    cout << "\nSkenario 1:\n";
    cout << "  Greedy : Rp " << hasilGreedy1.totalBunga
         << " | " << hasilGreedy1.durasiPelunasan << " bln"
         << " | " << setprecision(3) << hasilGreedy1.waktuKomputasiMs << " ms\n";
    cout << "  DP     : Rp " << setprecision(0) << hasilDP1.totalBunga
         << " | " << hasilDP1.durasiPelunasan << " bln"
         << " | " << setprecision(3) << hasilDP1.waktuKomputasiMs << " ms\n";
    double selisihSkenario1 = (hasilGreedy1.totalBunga - hasilDP1.totalBunga) / hasilDP1.totalBunga * 100.0;
    cout << "  Selisih Greedy vs DP: " << setprecision(1) << selisihSkenario1 << "%\n";

    cout << "\nSkenario 2:\n";
    cout << "  Greedy : Rp " << setprecision(0) << hasilGreedy2.totalBunga
         << " | " << hasilGreedy2.durasiPelunasan << " bln"
         << " | " << setprecision(3) << hasilGreedy2.waktuKomputasiMs << " ms\n";
    cout << "  DP     : Rp " << setprecision(0) << hasilDP2.totalBunga
         << " | " << hasilDP2.durasiPelunasan << " bln"
         << " | " << setprecision(3) << hasilDP2.waktuKomputasiMs << " ms\n";
    double selisihSkenario2 = (hasilGreedy2.totalBunga - hasilDP2.totalBunga) / hasilDP2.totalBunga * 100.0;
    cout << "  Selisih Greedy vs DP: " << setprecision(1) << selisihSkenario2 << "%\n";

    cout << "\nSkenario 3 (Monte Carlo):\n";
    cout << "  Avg Bunga       : Rp " << setprecision(0) << hasilMC.rataRataBunga << "\n";
    cout << "  Gagal Bayar     : " << setprecision(2) << hasilMC.probabilitasGagalBayar << "%\n";
    cout << "  Waktu Komputasi : " << setprecision(3) << hasilMC.waktuKomputasiMs << " ms\n";

    cout << "\n============================================================\n";
    cout << "  Selesai! Update angka-angka ini ke tabel makalah kamu.\n";
    cout << "============================================================\n";

    return 0;
}