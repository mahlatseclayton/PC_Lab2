#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <time.h>
#include <sys/time.h>
#include <omp.h>
#define BILLION  1000000000L;

int partition(int p, int r, float *data) {
    float x = data[p];
    int k = p;
    int l = r + 1;
    float t;
    
    while(1) {
        do
            k++;
        while((data[k] <= x) && (k < r));
        
        do
            l--;
        while(data[l] > x);
        
        while(k < l) {
            t = data[k];
            data[k] = data[l];
            data[l] = t;
            
            do
                k++;
            while(data[k] <= x);
            
            do
                l--;
            while(data[l] > x);
        }
        
        t = data[p];
        data[p] = data[l];
        data[l] = t;
        return l;
    }
}

void seq_qsort(int p, int r, float *data) {
    if(p < r) {
        int q = partition(p, r, data);
        seq_qsort(p, q-1, data);
        seq_qsort(q+1, r, data);
    }
}

// PARALLEL QUICKSORT USING SECTIONS/SECTION CONSTRUCT
void par_qsort_sec(int p, int r, float *data, int low_limit) {
    if(p < r) {
        int q = partition(p, r, data);
        
        if ((r - p) < low_limit) {
            // For small subarrays, use sequential sort
            seq_qsort(p, q-1, data);
            seq_qsort(q+1, r, data);
        } else {
            #pragma omp parallel sections
            {
                #pragma omp section
                par_qsort_sec(p, q-1, data, low_limit);
                
                #pragma omp section
                par_qsort_sec(q+1, r, data, low_limit);
            }
        }
    }
}

// PARALLEL QUICKSORT USING TASK CONSTRUCT
void par_qsort_task(int p, int r, float *data, int low_limit) {
    if(p < r) {
        int q = partition(p, r, data);
        
        if ((r - p) < low_limit) {
            // For small subarrays, use sequential sort
            seq_qsort(p, q-1, data);
            seq_qsort(q+1, r, data);
        } else {
            #pragma omp task
            par_qsort_task(p, q-1, data, low_limit);
            
            #pragma omp task
            par_qsort_task(q+1, r, data, low_limit);
            
            #pragma omp taskwait
        }
    }
}

void validate_sort(int n, float *data) {
    int i, flag = 1;
    for(i = 0; i < n-1; i++) {
        if(data[i] > data[i+1]) {
            flag = 0;
            break;
        }
    }
    if(flag)
        printf("Validate passed.\n");
    else
        printf("Validate failed.\n");    
}

int main(int argc, char *argv[]) {
    int i, n, low_limit;
    float *data, *data_copy1, *data_copy2;
    double start, s_time = 0.0, p_time_1 = 0.0, p_time_2 = 0.0;
    
    if(argc != 3) {
        printf("Usage: %s num_elems low_limit\n", argv[0]);
        return 1;
    }
    
    n = atoi(argv[1]);
    low_limit = atoi(argv[2]);
    
    /* allocate memory for arrays */
    data = (float*)malloc(sizeof(float) * n);
    data_copy1 = (float*)malloc(sizeof(float) * n);
    data_copy2 = (float*)malloc(sizeof(float) * n);
    
    if(!data || !data_copy1 || !data_copy2) {
        printf("Memory allocation failed!\n");
        return 1;
    }
    
    /* generate the array */
    srand(2024);
    for(i = 0; i < n; i++) {
        data[i] = 1.1 * rand() * 5000 / RAND_MAX;
        data_copy1[i] = data[i];
        data_copy2[i] = data[i];
    }

    // Sequential sort
    start = omp_get_wtime();
    seq_qsort(0, n-1, data);
    s_time = omp_get_wtime() - start;

    // Sections/Section parallel sort
    printf("Sections/section parallel sorting: ");
    start = omp_get_wtime();
    #pragma omp parallel
    {
        #pragma omp single
        par_qsort_sec(0, n-1, data_copy1, low_limit);
    }
    p_time_1 = omp_get_wtime() - start;
    validate_sort(n, data_copy1);
    
    // Task parallel sort
    printf("Task parallel sorting: ");
    start = omp_get_wtime();
    #pragma omp parallel
    {
        #pragma omp single
        par_qsort_task(0, n-1, data_copy2, low_limit);
    }
    p_time_2 = omp_get_wtime() - start;
    validate_sort(n, data_copy2);

    // Results
    printf("Sequential time: %lf s\n", s_time);
    printf("SECTIONS/SECTION Parallel time: %lf s\n", p_time_1);
    printf("TASK Parallel time: %lf s\n", p_time_2);
    printf("SECTIONS/SECTION Parallel speedup: %f\n", s_time/p_time_1);
    printf("TASK Parallel speedup: %f\n", s_time/p_time_2);
    printf("Done\n");
    
    free(data);
    free(data_copy1);
    free(data_copy2);
    return 0;
}