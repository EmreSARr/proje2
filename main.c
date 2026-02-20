#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

/* --- TENSOR TIPLERI --- */
typedef enum {
    DTYPE_FLOAT32,
    DTYPE_INT8
} TensorType;

/* --- TENSOR YAPISI (Bellek Dostu) --- */
typedef struct {
    int rows;
    int cols;
    int size;
    TensorType type;
    union {
        float* f32;
        int8_t* i8;
        void* raw;
    } data;
    float scale;
    int zero_point;
} TinyTensor;

/* --- TENSOR OLUSTUR --- */
TinyTensor* create_tensor(int rows, int cols, TensorType type) {
    TinyTensor* tensor = (TinyTensor*)malloc(sizeof(TinyTensor));
    tensor->rows = rows;
    tensor->cols = cols;
    tensor->size = rows * cols;
    tensor->type = type;
    tensor->scale = 1.0f;
    tensor->zero_point = 0;

    int bytes = (type == DTYPE_FLOAT32) ? sizeof(float) : sizeof(int8_t);
    tensor->data.raw = malloc(tensor->size * bytes);
    return tensor;
}

/* --- QUANTIZATION (Sikistirma Islemi) --- */
TinyTensor* quantize_tensor(TinyTensor* source) {
    int i;
    float min_val = 10000.0f, max_val = -10000.0f;
    
    /* 1. En kucuk ve en buyuk degerleri bul */
    for (i = 0; i < source->size; i++) {
        if (source->data.f32[i] < min_val) min_val = source->data.f32[i];
        if (source->data.f32[i] > max_val) max_val = source->data.f32[i];
    }

    /* 2. Olcekleme carpanini hesapla */
    float scale = (max_val - min_val) / 255.0f;
    int zero_point = (int)round(-min_val / scale) - 128;

    /* 3. Yeni sıkıştırılmış tensor olustur */
    TinyTensor* q_tensor = create_tensor(source->rows, source->cols, DTYPE_INT8);
    q_tensor->scale = scale;
    q_tensor->zero_point = zero_point;

    /* 4. Veriyi cevir (Float -> Int8) */
    for (i = 0; i < source->size; i++) {
        int32_t val = (int32_t)round(source->data.f32[i] / scale) + zero_point;
        /* Taşma kontrolü (Clamp) */
        if (val < -128) val = -128;
        if (val > 127) val = 127;
        q_tensor->data.i8[i] = (int8_t)val;
    }
    return q_tensor;
}

/* --- YAZDIRMA --- */
void print_tensor(TinyTensor* t, const char* isim) {
    int i, j;
    printf("\n--- %s ---\n", isim);
    for (i = 0; i < t->rows; i++) {
        for (j = 0; j < t->cols; j++) {
            int idx = i * t->cols + j;
            if (t->type == DTYPE_FLOAT32) printf("%6.2f ", t->data.f32[idx]);
            else printf("%4d ", t->data.i8[idx]);
        }
        printf("\n");
    }
}

/* --- ANA PROGRAM --- */
int main() {
    int i;
    /* Sensörden gelen örnek veriler */
    float ham_veri[] = { -1.5, 0.0, 1.2, 2.5, -0.8, 3.1, -3.0, 0.5, 10.0 };
    
    printf("=== TinyML Tensor Demo (Emre SAR) ===\n");
    printf("Platform: Online Cloud Compiler\n");

    /* 1. Float Tensor Olustur */
    TinyTensor* t1 = create_tensor(3, 3, DTYPE_FLOAT32);
    for(i=0; i<9; i++) t1->data.f32[i] = ham_veri[i];
    
    print_tensor(t1, "HAM SENSOR VERISI (Float32)");

    /* 2. Quantize Et */
    printf("\n>>> Quantization islemi baslatiliyor...\n");
    TinyTensor* t2 = quantize_tensor(t1);
    
    print_tensor(t2, "SIKISTIRILMIS VERI (Int8)");

    printf("\nIslem basariyla tamamlandi.\n");
    
    return 0;
}