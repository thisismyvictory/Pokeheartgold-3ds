#include <stdio.h>
extern int svcOutputDebugString(const char *str, int length);

void HgStubHit(const char *n)
{
    static const char *seen[1024];
    static int count;
    for (int i = 0; i < count; i++) {
        if (seen[i] == n) {
            return;
        }
    }
    if (count < 1024) {
        seen[count++] = n;
    }
    char b[128];
    int l = snprintf(b, sizeof(b), "STUB %s", n);
    svcOutputDebugString(b, l);
}

extern int svcOutputDebugString(const char *str, int length);
void HgDbg(const char *s)
{
    int n = 0;
    while (s[n] && n < 200) {
        n++;
    }
    svcOutputDebugString(s, n);
}

void HgDbgInt(const char *s, int v)
{
    char b[96];
    int l = snprintf(b, sizeof(b), "%s %d", s, v);
    svcOutputDebugString(b, l);
}

extern void *__real_OverlayManager_New(const void *t, void *a, int h);
void *__wrap_OverlayManager_New(const void *t, void *a, int h)
{
    HgDbgInt("OVM tmpl", (int)t);
    HgDbgInt("OVM init", t ? (int)*(const unsigned *)t : 0);
    return __real_OverlayManager_New(t, a, h);
}

extern int __real_Save_FileExists(void *s);
int __wrap_Save_FileExists(void *s)
{
    int r = __real_Save_FileExists(s);
    HgDbgInt("Save_FileExists", r);
    return r;
}

extern void __real_MainMenuUtil_StartFade(int a, int b, int *c, int d);
void __wrap_MainMenuUtil_StartFade(int a, int b, int *c, int d)
{
    HgDbgInt("StartFade type", a);
    HgDbgInt("StartFade next", b);
    __real_MainMenuUtil_StartFade(a, b, c, d);
}

extern int __real_IsPaletteFadeFinished(void);
int __wrap_IsPaletteFadeFinished(void)
{
    static int last = -1;
    int r = __real_IsPaletteFadeFinished();
    if (r != last) {
        last = r;
        HgDbgInt("FadeFinished", r);
    }
    return r;
}

extern void __real_OverlayManager_Delete(void *m);
void __wrap_OverlayManager_Delete(void *m)
{
    HgDbg("OVM delete");
    __real_OverlayManager_Delete(m);
}

extern int Ntr_MainEngineOnTop(void);
void HgScreenState(unsigned dispA, unsigned dispB, int hofsA, int hofsB)
{
    static unsigned a = 1, b = 1;
    static int top = -1;
    int t = Ntr_MainEngineOnTop();
    if (dispA != a || dispB != b || t != top) {
        a = dispA;
        b = dispB;
        top = t;
        HgDbgInt("mainOnTop", t);
        HgDbgInt("dispcntA", (int)dispA);
        HgDbgInt("dispcntB", (int)dispB);
        HgDbgInt("bg0hofsA", hofsA);
        HgDbgInt("bg0hofsB", hofsB);
    }
}

extern int __real_CommState_SetError(int k);
int __wrap_CommState_SetError(int k)
{
    HgDbgInt("CommState_SetError", k);
    return __real_CommState_SetError(k);
}

/* El port no tiene red: sin comprobación de errores de comunicación. */
void __wrap_CommState_CheckLinkError(int unused)
{
    static int once;
    (void)unused;
    if (!once) {
        once = 1;
        HgDbg("CheckLinkError anulado");
    }
}

unsigned char __wrap_CommState_GetErrorScreen(void)
{
    return 0;
}

extern void __real_ShowCommunicationError(int heap, unsigned error, unsigned code);
void __wrap_ShowCommunicationError(int heap, unsigned error, unsigned code)
{
    HgDbgInt("ShowCommErr tipo", (int)error);
    HgDbgInt("ShowCommErr lr", (int)__builtin_return_address(0));
    __real_ShowCommunicationError(heap, error, code);
}

extern void __real_PrintErrorMessageAndReset(void);
void __wrap_PrintErrorMessageAndReset(void)
{
    HgDbgInt("PrintErrorMessageAndReset lr", (int)__builtin_return_address(0));
    __real_PrintErrorMessageAndReset();
}

extern void __real_GF_AssertFail(void);
void __wrap_GF_AssertFail(void)
{
    HgDbgInt("GF_AssertFail lr", (int)__builtin_return_address(0));
    __real_GF_AssertFail();
}

extern void __real_Destroy2DGfxResObjMan(void *m);
void __wrap_Destroy2DGfxResObjMan(void *m)
{
    if (m == 0) {
        HgDbgInt("Destroy2DGfxResObjMan NULL lr", (int)__builtin_return_address(0));
    }
    __real_Destroy2DGfxResObjMan(m);
}
