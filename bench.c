#include <dbc/util/entrypoint.h>

// strlen benc
#if 0

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

// Function to create a string of specified length
char* create_string(size_t length) {
    char* str = (char*)malloc(length + 1);
    if (str == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    // Fill with random printable ASCII characters
    for (size_t i = 0; i < length; i++) {
        str[i] = 'a' + (rand() % 26);
    }
    str[length] = '\0';
    return str;
}

// Function to benchmark strlen
double benchmark_strlen(const char* str, int iterations) {
    clock_t start = clock();
    volatile size_t len; // Prevent optimization

    for (int i = 0; i < iterations; i++) {
        len = dbc_strlenC(str);
    }

    clock_t end = clock();
    return ((double)(end - start)) / CLOCKS_PER_SEC;
}

ErrorCode dbc_main(int argc, const char* const* argv) {
    srand(time(NULL));

    // Test different string lengths
    size_t lengths[] = {10, 100, 1000, 10000, 100000, 1000000};
    int num_lengths = sizeof(lengths) / sizeof(lengths[0]);
    int iterations = 1000000;

    printf("String Length | Time (seconds) | Iterations | Time per call (ns)\n");
    printf("-------------|----------------|------------|------------------\n");

    for (int i = 0; i < num_lengths; i++) {
        char* test_str = create_string(lengths[i]);
        double time_taken = benchmark_strlen(test_str, iterations);
        double time_per_call = (time_taken * 1e9) / iterations; // Convert to nanoseconds

        printf("%12zu | %14.6f | %10d | %18.2f\n",
               lengths[i], time_taken, iterations, time_per_call);

        free(test_str);
    }

    return 0;
}
#endif

#include <dbc/experimental/dobs.h>
#include <dbc/math/rng.h>
#include <dbc/util/profile.h>

ErrorCode dbc_main(int argc, const char* const* argv) {
    DBCDOBS dobs;
    dbc_dobsInit(&dobs, NULL);

    DBCDOBSKey company = dbc_dobsKeyCreate(&dobs, dbc_svlit("company"));
        DBCDOBSKey name = dbc_dobsKeyCreate(&dobs, dbc_svlit("name"));
        DBCDOBSKey founded = dbc_dobsKeyCreate(&dobs, dbc_svlit("founded"));
        DBCDOBSKey active = dbc_dobsKeyCreate(&dobs, dbc_svlit("active"));
        DBCDOBSKey ratings = dbc_dobsKeyCreate(&dobs, dbc_svlit("ratings"));
        DBCDOBSKey headquarters = dbc_dobsKeyCreate(&dobs, dbc_svlit("headquarters"));
            DBCDOBSKey city = dbc_dobsKeyCreate(&dobs, dbc_svlit("city"));
            DBCDOBSKey coordinates = dbc_dobsKeyCreate(&dobs, dbc_svlit("coordinates"));
                DBCDOBSKey lat = dbc_dobsKeyCreate(&dobs, dbc_svlit("lat"));
                DBCDOBSKey long_ = dbc_dobsKeyCreate(&dobs, dbc_svlit("long"));
    DBCDOBSKey products = dbc_dobsKeyCreate(&dobs, dbc_svlit("products"));
        DBCDOBSKey id = dbc_dobsKeyCreate(&dobs, dbc_svlit("id"));
        // name key reused
        DBCDOBSKey price = dbc_dobsKeyCreate(&dobs, dbc_svlit("price"));
        DBCDOBSKey instock = dbc_dobsKeyCreate(&dobs, dbc_svlit("instock"));
        DBCDOBSKey tags = dbc_dobsKeyCreate(&dobs, dbc_svlit("tags"));
        DBCDOBSKey specifications = dbc_dobsKeyCreate(&dobs, dbc_svlit("specifications"));
            DBCDOBSKey weight = dbc_dobsKeyCreate(&dobs, dbc_svlit("weight"));
            DBCDOBSKey dimensions = dbc_dobsKeyCreate(&dobs, dbc_svlit("dimensions"));
                DBCDOBSKey length = dbc_dobsKeyCreate(&dobs, dbc_svlit("length"));
                DBCDOBSKey width = dbc_dobsKeyCreate(&dobs, dbc_svlit("width"));
                DBCDOBSKey height = dbc_dobsKeyCreate(&dobs, dbc_svlit("height"));
        DBCDOBSKey powerConsumption = dbc_dobsKeyCreate(&dobs, dbc_svlit("powerConsumption"));
    DBCDOBSKey metadata = dbc_dobsKeyCreate(&dobs, dbc_svlit("metadata"));
        DBCDOBSKey lastUpdated = dbc_dobsKeyCreate(&dobs, dbc_svlit("lastUpdate"));
        DBCDOBSKey version = dbc_dobsKeyCreate(&dobs, dbc_svlit("version"));
        DBCDOBSKey debug = dbc_dobsKeyCreate(&dobs, dbc_svlit("debug"));
        DBCDOBSKey performance = dbc_dobsKeyCreate(&dobs, dbc_svlit("performance"));
            DBCDOBSKey avgLoadTime = dbc_dobsKeyCreate(&dobs, dbc_svlit("avgLoadTime"));
            DBCDOBSKey peakMemoryUsage = dbc_dobsKeyCreate(&dobs, dbc_svlit("peakMemoryUsage"));
            DBCDOBSKey metrics = dbc_dobsKeyCreate(&dobs, dbc_svlit("metrics"));

    DBCDOBSNode* ncompany = dbc_dobsNodeCreate(&dobs, company, NULL); // NULL parent for root level object
    ncompany->type = DBC_DOBS_NODE_CONTAINER;

        DBCDOBSNode* nname = dbc_dobsNodeCreate(&dobs, name, ncompany);
        nname->type = DBC_DOBS_NODE_TEXT;
        nname->text = dbc_strdup(dobs.allocator, "Acme Industries");

        DBCDOBSNode* nfounded = dbc_dobsNodeCreate(&dobs, founded, ncompany);
        nfounded->type = DBC_DOBS_NODE_U64;
        nfounded->boolean = 1942;

        DBCDOBSNode* nactive = dbc_dobsNodeCreate(&dobs, active, ncompany);
        nactive->type = DBC_DOBS_NODE_BOOL;
        nactive->boolean = true;

        DBCDOBSNode* nratings = dbc_dobsNodeCreate(&dobs, ratings, ncompany);
        nratings->type = DBC_DOBS_NODE_CONTAINER;

            DBCDOBSNode* nratings0 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, nratings); // NULL key for array entry
            nratings0->type = DBC_DOBS_NODE_F32;
            nratings0->type = 4.2;

            DBCDOBSNode* nratings1 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, nratings);
            nratings1->type = DBC_DOBS_NODE_F32;
            nratings1->f32 = 3.9f;

            DBCDOBSNode* nratings2 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, nratings);
            nratings2->type = DBC_DOBS_NODE_F32;
            nratings2->f32 = 4.7f;

            DBCDOBSNode* nratings3 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, nratings);
            nratings3->type = DBC_DOBS_NODE_F32;
            nratings3->f32 = 4.1f;

        DBCDOBSNode* nheadquarters = dbc_dobsNodeCreate(&dobs, headquarters, ncompany);
        nheadquarters->type = DBC_DOBS_NODE_CONTAINER;

            DBCDOBSNode* ncity = dbc_dobsNodeCreate(&dobs, city, nheadquarters);
            ncity->type = DBC_DOBS_NODE_TEXT;
            ncity->text = dbc_strdup(dobs.allocator, "Springfield");

            DBCDOBSNode* ncoordinates = dbc_dobsNodeCreate(&dobs, coordinates, nheadquarters);
            ncoordinates->type = DBC_DOBS_NODE_CONTAINER;

                DBCDOBSNode* nlat = dbc_dobsNodeCreate(&dobs, lat, ncoordinates);
                nlat->type = DBC_DOBS_NODE_F64;
                nlat->f64 = 44.123456;

                DBCDOBSNode* nlong = dbc_dobsNodeCreate(&dobs, long_, ncoordinates);
                nlong->type = DBC_DOBS_NODE_F64;
                nlong->f64 = -123.789012;

    DBCDOBSNode* nproducts = dbc_dobsNodeCreate(&dobs, products, NULL);
    nproducts->type = DBC_DOBS_NODE_CONTAINER;

        // First product
        DBCDOBSNode* nproduct0 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, nproducts);
        nproduct0->type = DBC_DOBS_NODE_CONTAINER;

            DBCDOBSNode* nid0 = dbc_dobsNodeCreate(&dobs, id, nproduct0);
            nid0->type = DBC_DOBS_NODE_TEXT;
            nid0->text = dbc_strdup(dobs.allocator, "P1001");

            DBCDOBSNode* nname0 = dbc_dobsNodeCreate(&dobs, name, nproduct0);
            nname0->type = DBC_DOBS_NODE_TEXT;
            nname0->text = dbc_strdup(dobs.allocator, "Widget Pro");

            DBCDOBSNode* nprice0 = dbc_dobsNodeCreate(&dobs, price, nproduct0);
            nprice0->type = DBC_DOBS_NODE_F64;
            nprice0->f64 = 299.99;

            DBCDOBSNode* ninstock0 = dbc_dobsNodeCreate(&dobs, instock, nproduct0);
            ninstock0->type = DBC_DOBS_NODE_BOOL;
            ninstock0->boolean = true;

            DBCDOBSNode* ntags0 = dbc_dobsNodeCreate(&dobs, tags, nproduct0);
            ntags0->type = DBC_DOBS_NODE_CONTAINER;

                DBCDOBSNode* ntag00 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, ntags0);
                ntag00->type = DBC_DOBS_NODE_TEXT;
                ntag00->text = dbc_strdup(dobs.allocator, "electronics");

                DBCDOBSNode* ntag01 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, ntags0);
                ntag01->type = DBC_DOBS_NODE_TEXT;
                ntag01->text = dbc_strdup(dobs.allocator, "professional");

                DBCDOBSNode* ntag02 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, ntags0);
                ntag02->type = DBC_DOBS_NODE_TEXT;
                ntag02->text = dbc_strdup(dobs.allocator, "bestseller");

            DBCDOBSNode* nspecs0 = dbc_dobsNodeCreate(&dobs, specifications, nproduct0);
            nspecs0->type = DBC_DOBS_NODE_CONTAINER;

                DBCDOBSNode* nweight0 = dbc_dobsNodeCreate(&dobs, weight, nspecs0);
                nweight0->type = DBC_DOBS_NODE_F32;
                nweight0->f32 = 1.5f;

                DBCDOBSNode* ndimensions0 = dbc_dobsNodeCreate(&dobs, dimensions, nspecs0);
                ndimensions0->type = DBC_DOBS_NODE_CONTAINER;

                    DBCDOBSNode* nlength0 = dbc_dobsNodeCreate(&dobs, length, ndimensions0);
                    nlength0->type = DBC_DOBS_NODE_F32;
                    nlength0->f32 = 10.0f;

                    DBCDOBSNode* nwidth0 = dbc_dobsNodeCreate(&dobs, width, ndimensions0);
                    nwidth0->type = DBC_DOBS_NODE_F32;
                    nwidth0->f32 = 5.0f;

                    DBCDOBSNode* nheight0 = dbc_dobsNodeCreate(&dobs, height, ndimensions0);
                    nheight0->type = DBC_DOBS_NODE_F32;
                    nheight0->f32 = 3.0f;

                DBCDOBSNode* npowercons0 = dbc_dobsNodeCreate(&dobs, powerConsumption, nspecs0);
                npowercons0->type = DBC_DOBS_NODE_U64;
                npowercons0->u64 = 75;

        // Second product
        DBCDOBSNode* nproduct1 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, nproducts);
        nproduct1->type = DBC_DOBS_NODE_CONTAINER;

            DBCDOBSNode* nid1 = dbc_dobsNodeCreate(&dobs, id, nproduct1);
            nid1->type = DBC_DOBS_NODE_TEXT;
            nid1->text = dbc_strdup(dobs.allocator, "P1002");

            DBCDOBSNode* nname1 = dbc_dobsNodeCreate(&dobs, name, nproduct1);
            nname1->type = DBC_DOBS_NODE_TEXT;
            nname1->text = dbc_strdup(dobs.allocator, "MicroGadget");

            DBCDOBSNode* nprice1 = dbc_dobsNodeCreate(&dobs, price, nproduct1);
            nprice1->type = DBC_DOBS_NODE_F64;
            nprice1->f64 = 149.50;

            DBCDOBSNode* ninstock1 = dbc_dobsNodeCreate(&dobs, instock, nproduct1);
            ninstock1->type = DBC_DOBS_NODE_BOOL;
            ninstock1->boolean = false;

            DBCDOBSNode* ntags1 = dbc_dobsNodeCreate(&dobs, tags, nproduct1);
            ntags1->type = DBC_DOBS_NODE_CONTAINER;

                DBCDOBSNode* ntag10 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, ntags1);
                ntag10->type = DBC_DOBS_NODE_TEXT;
                ntag10->text = dbc_strdup(dobs.allocator, "electronics");

                DBCDOBSNode* ntag11 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, ntags1);
                ntag11->type = DBC_DOBS_NODE_TEXT;
                ntag11->text = dbc_strdup(dobs.allocator, "compact");

            DBCDOBSNode* nspecs1 = dbc_dobsNodeCreate(&dobs, specifications, nproduct1);
            nspecs1->type = DBC_DOBS_NODE_CONTAINER;

                DBCDOBSNode* nweight1 = dbc_dobsNodeCreate(&dobs, weight, nspecs1);
                nweight1->type = DBC_DOBS_NODE_F32;
                nweight1->f32 = 0.3f;

                DBCDOBSNode* ndimensions1 = dbc_dobsNodeCreate(&dobs, dimensions, nspecs1);
                ndimensions1->type = DBC_DOBS_NODE_CONTAINER;

                    DBCDOBSNode* nlength1 = dbc_dobsNodeCreate(&dobs, length, ndimensions1);
                    nlength1->type = DBC_DOBS_NODE_F32;
                    nlength1->f32 = 4.0f;

                    DBCDOBSNode* nwidth1 = dbc_dobsNodeCreate(&dobs, width, ndimensions1);
                    nwidth1->type = DBC_DOBS_NODE_F32;
                    nwidth1->f32 = 2.0f;

                    DBCDOBSNode* nheight1 = dbc_dobsNodeCreate(&dobs, height, ndimensions1);
                    nheight1->type = DBC_DOBS_NODE_F32;
                    nheight1->f32 = 1.0f;

                DBCDOBSNode* npowercons1 = dbc_dobsNodeCreate(&dobs, powerConsumption, nspecs1);
                npowercons1->type = DBC_DOBS_NODE_U64;
                npowercons1->u64 = 15;

    DBCDOBSNode* nmetadata = dbc_dobsNodeCreate(&dobs, metadata, NULL);
    nmetadata->type = DBC_DOBS_NODE_CONTAINER;

        DBCDOBSNode* nlastUpdated = dbc_dobsNodeCreate(&dobs, lastUpdated, nmetadata);
        nlastUpdated->type = DBC_DOBS_NODE_U64;
        nlastUpdated->u64 = 1707091234;

        DBCDOBSNode* nversion = dbc_dobsNodeCreate(&dobs, version, nmetadata);
        nversion->type = DBC_DOBS_NODE_TEXT;
        nversion->text = dbc_strdup(dobs.allocator, "2.1.0");

        DBCDOBSNode* ndebug = dbc_dobsNodeCreate(&dobs, debug, nmetadata);
        ndebug->type = DBC_DOBS_NODE_BOOL;
        ndebug->boolean = false;

        DBCDOBSNode* nperformance = dbc_dobsNodeCreate(&dobs, performance, nmetadata);
        nperformance->type = DBC_DOBS_NODE_CONTAINER;

            DBCDOBSNode* navgLoadTime = dbc_dobsNodeCreate(&dobs, avgLoadTime, nperformance);
            navgLoadTime->type = DBC_DOBS_NODE_F64;
            navgLoadTime->f64 = 0.123;

            DBCDOBSNode* npeakMemoryUsage = dbc_dobsNodeCreate(&dobs, peakMemoryUsage, nperformance);
            npeakMemoryUsage->type = DBC_DOBS_NODE_U64;
            npeakMemoryUsage->u64 = 45678;

            DBCDOBSNode* nmetrics = dbc_dobsNodeCreate(&dobs, metrics, nperformance);
            nmetrics->type = DBC_DOBS_NODE_CONTAINER;

                DBCDOBSNode* nmetrics0 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, nmetrics);
                nmetrics0->type = DBC_DOBS_NODE_F64;
                nmetrics0->f64 = 12.3;

                DBCDOBSNode* nmetrics1 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, nmetrics);
                nmetrics1->type = DBC_DOBS_NODE_F64;
                nmetrics1->f64 = 45.6;

                DBCDOBSNode* nmetrics2 = dbc_dobsNodeCreate(&dobs, DBC_DOBS_NULLKEY, nmetrics);
                nmetrics2->type = DBC_DOBS_NODE_F64;
                nmetrics2->f64 = 78.9;


    DBCDOBSNode* ncomptest = dbc_dobsNodeGet(&dobs, company, NULL);
    DBC_ASSERT(ncomptest && ncomptest->type == DBC_DOBS_NODE_CONTAINER, "Company wrong");

    DBCDOBSNode* nactivetest = dbc_dobsNodeGet(&dobs, active, ncomptest);
    DBC_ASSERT(nactivetest && nactivetest->type == DBC_DOBS_NODE_BOOL && nactivetest->boolean, "Active wrong")


    DBCDOBSKey paths[][8] = {
        { company, name, DBC_DOBS_NULLKEY },
        { company, founded, DBC_DOBS_NULLKEY },
        { company, active, DBC_DOBS_NULLKEY },
        { company, headquarters, city, DBC_DOBS_NULLKEY },
        { company, headquarters, coordinates, lat, DBC_DOBS_NULLKEY },
        { company, headquarters, coordinates, long_, DBC_DOBS_NULLKEY },
    };

    DBCMersenne mt;
    dbc_mersenneDefault(&mt);

    DBCProf prof = dbc_profInit("dobs", NULL);

    #define TEST_COUNT 100000
    int32_t nums[TEST_COUNT] = {0};
    for(size_t i = 0; i < TEST_COUNT; i++) {
        nums[i] = dbc_mersennei32Range(&mt, 0, 5);
    }

    profile(&prof) {
        for(size_t i = 0; i < TEST_COUNT; i++) {
            DBCDOBSKey* path = paths[nums[i]];
            DBCDOBSNode* node = dbc_dobsNodePath(&dobs, path);
            //dbc_print("{char*}", node ? node->key : "(null)");
        }
    }

    dbc_print("NS: {int64_t}, MS: {double}", prof.elapsed[0].tv_nsec, (double)(prof.elapsed[0].tv_nsec) / 1000000.0);

    return ERR_SUCCESS;
}
