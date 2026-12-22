#include <jni.h>
#include <string>

// JNI-имя: Java_<пакет_с_подчёркиваниями>_<класс>_<метод>
// Поставьте breakpoint на следующую функцию и запустите Debug в Android Studio.
extern "C" JNIEXPORT jstring JNICALL
Java_com_cppandroid_app_MainActivity_nativeMessage(JNIEnv* env, jobject /* this */) {
    std::string message = "Hello from C++";
    return env->NewStringUTF(message.c_str());
}
