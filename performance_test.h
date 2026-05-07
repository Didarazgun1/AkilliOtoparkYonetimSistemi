#ifndef PERFORMANCE_TEST_H
#define PERFORMANCE_TEST_H

#include "AkilliOtopark.h" // We will need to create this or include the structs from main file.

// Otopark struct'ı AkilliOtopark.c içinde tanımlı.
// Ancak AkilliOtopark.c içindeki struct'ları extern veya header ile almak gerekir.
// Modülerliği bozmamak adına AkilliOtopark.c içinden de çağrılabilecek bir fonksiyon yazabiliriz.

void performansTestiCalistir(int kayitSayisi);

#endif
