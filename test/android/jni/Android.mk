LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE    := libtest
LOCAL_CFLAGS    := -Wpedantic -Werror=pedantic
LOCAL_SRC_FILES := ../../libtest.c
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)

LOCAL_MODULE := testprog
LOCAL_CFLAGS := -Wpedantic -Werror=pedantic
LOCAL_SRC_FILES := ../../testprog.c ../../testlazybinding.c ../../../plthook_elf.c
LOCAL_C_INCLUDES := $(LOCAL_PATH)/../.. $(LOCAL_PATH)/../../..
LOCAL_SHARED_LIBRARIES := libtest

include $(BUILD_EXECUTABLE)
