/*
 * Copyright 2020-2025 Ryan Powell <ryan@nable-embedded.io> and
 * esp-nimble-cpp, NimBLE-Arduino contributors.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef NIMBLE_CPP_UTILS_H_
#define NIMBLE_CPP_UTILS_H_

#include "syscfg/syscfg.h"
#if CONFIG_BT_NIMBLE_ENABLED

# ifndef MYNEWT_VAL_NIMBLE_CPP_DEBUG_ASSERT_ENABLED
#  if defined(CONFIG_NIMBLE_CPP_DEBUG_ASSERT_ENABLED)
#   define MYNEWT_VAL_NIMBLE_CPP_DEBUG_ASSERT_ENABLED CONFIG_NIMBLE_CPP_DEBUG_ASSERT_ENABLED
#  else
#   define MYNEWT_VAL_NIMBLE_CPP_DEBUG_ASSERT_ENABLED (0)
#  endif
# endif

# if MYNEWT_VAL(NIMBLE_CPP_DEBUG_ASSERT_ENABLED) && !defined NDEBUG
void nimble_cpp_assert(const char* file, unsigned line) __attribute((weak, noreturn));
#  define NIMBLE_ATT_VAL_FILE (__builtin_strrchr(__FILE__, '/') ? __builtin_strrchr(__FILE__, '/') + 1 : __FILE__)
#  define NIMBLE_CPP_DEBUG_ASSERT(cond)                     \
      if (!(cond)) {                                        \
          nimble_cpp_assert(NIMBLE_ATT_VAL_FILE, __LINE__); \
      }
# else
#  define NIMBLE_CPP_DEBUG_ASSERT(cond) (void(0))
# endif

# ifdef USING_NIMBLE_ARDUINO_HEADERS
#  include "nimble/nimble/include/nimble/nimble_npl.h"
# else
#  include "nimble/nimble_npl.h"
# endif

# include <cstdint>
# include <string>
# include <atomic>

class NimBLEAddress;
struct ble_npl_sem;

/**
 * @brief A BLE Utility class with methods for debugging and general purpose use.
 */
class NimBLEUtils {
  public:
    /**
     * @brief A simple spinlock guard for atomic_flag.
     * @details Acquires the lock on construction and releases it on destruction.
     */
    class SpinGuard {
      public:
        explicit SpinGuard(std::atomic_flag& flag);
        ~SpinGuard();

      private:
        std::atomic_flag& m_flag;
    };

    /**
     * @brief A structure to hold data for a task that is waiting for a response.
     * @details This structure is used in conjunction with NimBLEUtils::taskWait() and NimBLEUtils::taskRelease().
     * All items are optional; the internal semaphore entry is assigned in taskWait().
     */
    struct TaskData {
        TaskData(void* pInstance = nullptr, int flags = 0, void* buf = nullptr);
        ~TaskData()                          = default;
        TaskData(const TaskData&)            = delete;
        TaskData& operator=(const TaskData&) = delete;

        void*       m_pInstance{nullptr};
        mutable int m_flags{0};
        void*       m_pBuf{nullptr};

      private:
        friend class NimBLEUtils;
        mutable ble_npl_sem       m_sem{};
        mutable bool              m_hasSem{false};
        mutable const TaskData*   m_pNext{nullptr};
        mutable std::atomic<bool> m_released{false};
    };

    static const char*       gapEventToString(uint8_t eventType);
    static std::string       dataToHexString(const uint8_t* source, uint8_t length);
    static const char*       advTypeToString(uint8_t advType);
    static const char*       returnCodeToString(int rc);
    static NimBLEAddress     generateAddr(bool nrpa);
    static bool              taskWait(const TaskData& taskData, uint32_t timeout);
    static void              taskRelease(const TaskData& taskData, int rc = 0);
    static constexpr uint8_t hexToByte(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return 0xFF;
    }

  private:
    friend class NimBLEDevice;
    static void deinit();

    static std::atomic_flag m_taskSemLock;
    static const TaskData*  m_pActiveTasks;
};

#endif // CONFIG_BT_NIMBLE_ENABLED
#endif // NIMBLE_CPP_UTILS_H_
