#include "dbc/render/vulkan/vkwindowmanager.h"

#include "dbc/system/time.h"
#include "dbc/render/vulkan/vkutilfuncs.h"

#include "dbc/render/vulkan/vkrenderer.h"




#define VK_VERBOSE(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_VERBOSE, __VA_ARGS__)
#define VK_TRACE(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_TRACE, __VA_ARGS__)
#define VK_INFO(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_INFO, __VA_ARGS__)
#define VK_WARN(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_WARN, __VA_ARGS__)
#define VK_ERROR(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_ERROR, __VA_ARGS__)
#define VK_FATAL(...) dbc_logWrite(self->parent->vklog, DBC_LOGLEVEL_FATAL, __VA_ARGS__)


/** Step 2. Add the window to the window list
 * @param self
 * @param window
 * @return
 */
static ErrorCode dbc_windowAddList(VkWindowManager* self, DBCOptWindow* window) {
    for(size_t i = 0; i < self->windowCount; i++) {
        if (self->windows[i] == window) { return ERR_SUCCESS; }
    }


    if (self->windowCount >= self->windowCap) {
        size_t curBytes = self->windowCap * sizeof(DBCOptWindow*);
        size_t tgtCount = self->windowCap == 0 ? 10 : self->windowCap * 2;
        size_t tgtBytes = tgtCount * sizeof(DBCOptWindow*);

        void* newMem = dbc_allocOrResize(self->alloc, self->windows, curBytes, tgtBytes);
        if (!newMem) {
            return ERR_ALLOC_FAIL;
        }

        self->windows = newMem;
    }

    self->windows[self->windowCount++] = window;
    return ERR_SUCCESS;
}


static ErrorCode dbc_windowMethodResize(DBCOptWindow* window) {
    VkWindowData* data = window->scope;
    return data->stateManagement.recreateSwapchain(data, false);
}

ErrorCode __dbc_vkwmBindWindow(VkWindowManager* self, DBCOptWindow* window, bool isFirstBinding, DBCWindowAttachments attachments) {

    ErrorCode code;

    if (window->scope == NULL) {
        VkWindowData* data = dbc_vkWindowDataInit(window, VK_FRAMES_IN_FLIGHT, attachments);
        if (!data) { return ERR_ALLOC_FAIL; }

        window->scope = data;
    }

    VkWindowData* data = window->scope;
    data->renderer = self->parent;

    if ((code = data->stateManagement.createSurface(data))) { return code; }

    if (isFirstBinding) { return ERR_SUCCESS; }

    if ((code = data->stateManagement.createSwapchain(data))) { return code; }
    if ((code = data->stateManagement.createPoolsAndBuffers(data))) { return code; }
    if ((code = data->stateManagement.createFrameBufffers(data))) { return code; }
    if ((code = data->stateManagement.createFrameStates(data))) { return code; }
    if ((code = data->stateManagement.createSyncPrimitives(data))) { return code; }

    window->vtable.renderResize = dbc_windowMethodResize;

    return ERR_SUCCESS;
}

ErrorCode __dbc_vkwmUnbindWindow(VkWindowManager* self, DBCOptWindow* window) {
    if (!window->scope) { return ERR_SUCCESS; }

    VkWindowData* data = window->scope;

    window->vtable.renderResize = NULL;

    ErrorCode code;
    if ((code = self->waitWindowInactive(self, window))) {
        return code;
    }

    data->stateManagement.destroySyncPrimitives(data);
    data->stateManagement.destroyFrameStates(data);
    data->stateManagement.destroyFrameBuffers(data);
    data->stateManagement.destroyPoolsAndBuffers(data);
    data->stateManagement.destroySwapchain(data);
    data->stateManagement.destroySurface(data);

    data->stateManagement.deinit(data);
    window->scope = NULL;

    bool found = false;
    size_t windex = 0;
    for(size_t i = 0; i < self->windowCount; i++) {
        if (self->windows[i] == window) {
            windex = i;
            found = true;
            break;
        }
    }

    if (found) {
        if (windex == self->windowCount - 1) {
            self->windowCount--;
        }
        else {
            memmove(self->windows + windex, self->windows + windex + 1, (self->windowCount - windex) * sizeof(self->windows[0]));
            self->windowCount--;
        }
    }

    return ERR_SUCCESS;
}

ErrorCode __dbc_vkwmMakeAtive(VkWindowManager* self, DBCOptWindow* window) {
    self->activeWindow = window;
    return ERR_SUCCESS;
}

VkWindowData* __dbc_vkwmWindowData(VkWindowManager* self, DBCOptWindow* window) {
    return (VkWindowData*)window->scope;
}

ErrorCode __dbc_vkwmWaitWindowInactive(VkWindowManager* self, DBCOptWindow* window) {
    VkWindowData* data = window->scope;
    if (!data || !data->windowSync.inFlightFences) { return ERR_INVALID_STATE; }

    uint64_t wait = 1000000000; // 1 sec in ns
    return dbc_vkErrToDBCErr(vkWaitForFences(self->parent->global.device, data->framesInFlight , data->windowSync.inFlightFences, VK_TRUE, wait));
}


void __dbc_vkwmDeinit(VkWindowManager* self) {

    if (self->windows) {
        for(size_t i = 0; i < self->windowCount; i++) {
            self->unbindWindow(self, self->windows[i]);
        }

        dbc_free(self->alloc, self->windows);
    }

    if (self->renderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(self->parent->global.device, self->renderPass, self->parent->global.cpualloc);
    }

    memset(self, 0, sizeof(*self));
}

ErrorCode dbc_vkWindowManagerInit(VkWindowManager* winman, VkRenderer* parent) {
    memset(winman, 0, sizeof(*winman));
    winman->alloc = parent->alloc;
    winman->parent = parent;

    winman->bindWindow = __dbc_vkwmBindWindow;
    winman->unbindWindow = __dbc_vkwmUnbindWindow;
    winman->makeActive = __dbc_vkwmMakeAtive;
    winman->windowData = __dbc_vkwmWindowData;
    winman->deinit = __dbc_vkwmDeinit;
    winman->waitWindowInactive = __dbc_vkwmWaitWindowInactive;

    return ERR_SUCCESS;
}
