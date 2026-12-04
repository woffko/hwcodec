#include "linux.h"
#include "../../log.h"
#include <cstring>
#include <dlfcn.h>
#include <errno.h>
#include <signal.h>
#include <sys/prctl.h>

#ifdef HWCODEC_HAVE_NV_CODEC_HEADERS
#include <dynlink_cuda.h>
#include <dynlink_loader.h>

int linux_support_nv(int encode)
{
  CudaFunctions *cuda = nullptr;
  if (cuda_load_functions(&cuda, nullptr) < 0) {
    return -1;
  }

  int result;
  if (encode != 0) {
    NvencFunctions *nvenc = nullptr;
    result = nvenc_load_functions(&nvenc, nullptr);
    nvenc_free_functions(&nvenc);
  } else {
    CuvidFunctions *cuvid = nullptr;
    result = cuvid_load_functions(&cuvid, nullptr);
    cuvid_free_functions(&cuvid);
  }
  cuda_free_functions(&cuda);
  return result;
}
#else
int linux_support_nv(int)
{
  return -1;
}
#endif

int linux_support_amd()
{
#if defined(__x86_64__) || defined(__aarch64__)
#define AMF_DLL_NAME L"libamfrt64.so.1"
#define AMF_DLL_NAMEA "libamfrt64.so.1"
#else
#define AMF_DLL_NAME L"libamfrt32.so.1"
#define AMF_DLL_NAMEA "libamfrt32.so.1"
#endif
  void *handle = dlopen(AMF_DLL_NAMEA, RTLD_LAZY);
  if (!handle)
  {
    return -1;
  }
  dlclose(handle);
  return 0;
}

int linux_support_intel()
{
  const char *libs[] =
      {"libvpl.so", "libmfx.so", "libmfx-gen.so.1.2", "libmfxhw64.so.1"};
  for (size_t i = 0; i < sizeof(libs) / sizeof(libs[0]); i++)
  {
    void *handle = dlopen(libs[i], RTLD_LAZY);
    if (handle)
    {
      dlclose(handle);
      return 0;
    }
  }
  return -1;
}

int setup_parent_death_signal() {
  // Set up parent death signal to ensure this process dies if parent dies
  // This prevents orphaned processes especially when running with different
  // user permissions
  int ret = prctl(PR_SET_PDEATHSIG, SIGKILL);
  if (ret != 0) {
    LOG_ERROR(std::string("Failed to set parent death signal:") + std::to_string(errno));
    return -1;
  } else {
    return 0;
  }
}
