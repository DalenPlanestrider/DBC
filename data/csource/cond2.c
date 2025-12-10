#if 1
void iShouldBeVislble();
#else
void iShouldNotBeVisible();
#endif

#if 0
void iShouldNotBeVisible();
#elif 1
void iShouldBeVislble();
#else
void iShouldNotBeVisible();
#endif

#if 0
void iShouldNotBeVisible();
#elif 1 - 1
void iShouldNotBeVisible();
#elif 1
void iShouldBeVislble();
#else
void iShouldNotBeVisible();
#endif

#if 1
    #if 2
void iShouldBeVislble();
    #else
void iShouldNotBeVisible();
    #endif
#else
    #if 3
void iShouldNotBeVisible();
    #else
void iShouldNotBeVisible();
    #endif
#endif

