#pragma once

#include <android/asset_manager.h>
#include <android/log.h>
#include <jni.h>
#include <fcntl.h>
#include <unistd.h>
#include <string>

struct MallMusic {
    jobject player = nullptr;
    jobject reverb = nullptr;
    jmethodID setDataSource = nullptr;
    jmethodID setLooping = nullptr;
    jmethodID prepare = nullptr;
    jmethodID start = nullptr;
    jmethodID pause = nullptr;
    jmethodID seekTo = nullptr;
    jmethodID setVolume = nullptr;
    jmethodID getAudioSessionId = nullptr;
    bool prepared = false;
    bool playing = false;

    static bool check(JNIEnv* env, const char* operation) {
        if (!env->ExceptionCheck()) return true;
        __android_log_print(ANDROID_LOG_ERROR, "manor", "Mall music failed at %s", operation);
        env->ExceptionDescribe();
        env->ExceptionClear();
        return false;
    }

    bool load(android_app* app, JNIEnv* env) {
        AAsset* asset = AAssetManager_open(app->activity->assetManager, "mall_music.mp3", AASSET_MODE_STREAMING);
        if (!asset) {
            __android_log_print(ANDROID_LOG_ERROR, "manor", "Mall music asset is missing");
            return false;
        }

        const std::string path = std::string(app->activity->internalDataPath) + "/mall_music.mp3";
        const int fd = open(path.c_str(), O_CREAT | O_TRUNC | O_WRONLY, 0600);
        if (fd < 0) {
            __android_log_print(ANDROID_LOG_ERROR, "manor", "Could not create private mall music file");
            AAsset_close(asset);
            return false;
        }

        char buffer[16384];
        bool copied = true;
        for (;;) {
            const int count = AAsset_read(asset, buffer, sizeof(buffer));
            if (count == 0) break;
            if (count < 0) {
                copied = false;
                break;
            }
            int offset = 0;
            while (offset < count) {
                const ssize_t written = write(fd, buffer + offset, static_cast<size_t>(count - offset));
                if (written <= 0) {
                    copied = false;
                    break;
                }
                offset += static_cast<int>(written);
            }
            if (!copied) break;
        }
        close(fd);
        AAsset_close(asset);
        if (!copied) {
            __android_log_print(ANDROID_LOG_ERROR, "manor", "Could not copy mall music asset");
            return false;
        }

        jclass playerClass = env->FindClass("android/media/MediaPlayer");
        if (!check(env, "find MediaPlayer") || !playerClass) return false;
        const jmethodID constructor = env->GetMethodID(playerClass, "<init>", "()V");
        setDataSource = env->GetMethodID(playerClass, "setDataSource", "(Ljava/lang/String;)V");
        setLooping = env->GetMethodID(playerClass, "setLooping", "(Z)V");
        prepare = env->GetMethodID(playerClass, "prepare", "()V");
        start = env->GetMethodID(playerClass, "start", "()V");
        pause = env->GetMethodID(playerClass, "pause", "()V");
        seekTo = env->GetMethodID(playerClass, "seekTo", "(I)V");
        setVolume = env->GetMethodID(playerClass, "setVolume", "(FF)V");
        getAudioSessionId = env->GetMethodID(playerClass, "getAudioSessionId", "()I");
        if (!check(env, "look up MediaPlayer methods") || !constructor || !setDataSource ||
            !setLooping || !prepare || !start || !pause || !seekTo || !setVolume || !getAudioSessionId) {
            env->DeleteLocalRef(playerClass);
            return false;
        }

        jobject localPlayer = env->NewObject(playerClass, constructor);
        if (!check(env, "create MediaPlayer") || !localPlayer) {
            env->DeleteLocalRef(playerClass);
            return false;
        }
        player = env->NewGlobalRef(localPlayer);
        env->DeleteLocalRef(localPlayer);
        env->DeleteLocalRef(playerClass);
        if (!check(env, "retain MediaPlayer") || !player) return false;

        jstring source = env->NewStringUTF(path.c_str());
        env->CallVoidMethod(player, setDataSource, source);
        env->DeleteLocalRef(source);
        if (!check(env, "set music source")) return false;
        env->CallVoidMethod(player, setLooping, JNI_TRUE);
        return check(env, "enable music loop");
    }

    void enableReverb(JNIEnv* env) {
        const jint session = env->CallIntMethod(player, getAudioSessionId);
        if (!check(env, "get audio session")) return;

        jclass reverbClass = env->FindClass("android/media/audiofx/EnvironmentalReverb");
        if (!check(env, "find EnvironmentalReverb") || !reverbClass) return;
        const jmethodID constructor = env->GetMethodID(reverbClass, "<init>", "(II)V");
        const jmethodID enabled = env->GetMethodID(reverbClass, "setEnabled", "(Z)I");
        const jmethodID room = env->GetMethodID(reverbClass, "setRoomLevel", "(S)V");
        const jmethodID roomHigh = env->GetMethodID(reverbClass, "setRoomHFLevel", "(S)V");
        const jmethodID decay = env->GetMethodID(reverbClass, "setDecayTime", "(I)V");
        const jmethodID decayHigh = env->GetMethodID(reverbClass, "setDecayHFRatio", "(S)V");
        const jmethodID reflections = env->GetMethodID(reverbClass, "setReflectionsLevel", "(S)V");
        const jmethodID reflectionsDelay = env->GetMethodID(reverbClass, "setReflectionsDelay", "(I)V");
        const jmethodID reverbLevel = env->GetMethodID(reverbClass, "setReverbLevel", "(S)V");
        const jmethodID diffusion = env->GetMethodID(reverbClass, "setDiffusion", "(S)V");
        const jmethodID density = env->GetMethodID(reverbClass, "setDensity", "(S)V");
        if (!check(env, "look up reverb methods") || !constructor || !enabled || !room ||
            !roomHigh || !decay || !decayHigh || !reflections || !reflectionsDelay ||
            !reverbLevel || !diffusion || !density) {
            env->DeleteLocalRef(reverbClass);
            return;
        }

        jobject localReverb = env->NewObject(reverbClass, constructor, 0, session);
        if (!check(env, "create EnvironmentalReverb") || !localReverb) {
            env->DeleteLocalRef(reverbClass);
            return;
        }
        reverb = env->NewGlobalRef(localReverb);
        env->DeleteLocalRef(localReverb);
        if (!check(env, "retain EnvironmentalReverb") || !reverb) {
            env->DeleteLocalRef(reverbClass);
            return;
        }

        env->CallVoidMethod(reverb, room, static_cast<jshort>(-1000));
        if (!check(env, "set reverb room")) goto done;
        env->CallVoidMethod(reverb, roomHigh, static_cast<jshort>(-500));
        if (!check(env, "set reverb high-frequency level")) goto done;
        env->CallVoidMethod(reverb, decay, static_cast<jint>(3200));
        if (!check(env, "set reverb decay")) goto done;
        env->CallVoidMethod(reverb, decayHigh, static_cast<jshort>(700));
        if (!check(env, "set reverb high-frequency decay")) goto done;
        env->CallVoidMethod(reverb, reflections, static_cast<jshort>(-1000));
        if (!check(env, "set reverb reflections")) goto done;
        env->CallVoidMethod(reverb, reflectionsDelay, static_cast<jint>(80));
        if (!check(env, "set reverb reflection delay")) goto done;
        env->CallVoidMethod(reverb, reverbLevel, static_cast<jshort>(-800));
        if (!check(env, "set reverb level")) goto done;
        env->CallVoidMethod(reverb, diffusion, static_cast<jshort>(850));
        if (!check(env, "set reverb diffusion")) goto done;
        env->CallVoidMethod(reverb, density, static_cast<jshort>(900));
        if (!check(env, "set reverb density")) goto done;
        const jint status = env->CallIntMethod(reverb, enabled, JNI_TRUE);
        if (!check(env, "enable EnvironmentalReverb")) goto done;
        if (status != 0) {
            __android_log_print(ANDROID_LOG_WARN, "manor", "Environmental reverb is unavailable");
            env->DeleteGlobalRef(reverb);
            reverb = nullptr;
        }
    done:
        env->DeleteLocalRef(reverbClass);
    }

    void play(JNIEnv* env, float volume) {
        if (!player) return;
        if (!prepared) {
            env->CallVoidMethod(player, prepare);
            if (!check(env, "prepare music")) return;
            prepared = true;
            enableReverb(env);
        }
        env->CallVoidMethod(player, setVolume, volume, volume);
        if (!check(env, "set music volume")) return;
        env->CallVoidMethod(player, start);
        if (check(env, "start music")) playing = true;
    }

    void setVolume(JNIEnv* env, float volume) {
        if (!player || !prepared || !playing) return;
        env->CallVoidMethod(player, setVolume, volume, volume);
        check(env, "update music volume");
    }

    void stop(JNIEnv* env) {
        if (!player || !prepared || !playing) return;
        env->CallVoidMethod(player, pause);
        if (!check(env, "pause music")) return;
        env->CallVoidMethod(player, seekTo, 0);
        if (check(env, "rewind music")) playing = false;
    }

    void release(JNIEnv* env) {
        if (player && playing) {
            env->CallVoidMethod(player, pause);
            check(env, "pause music on shutdown");
        }
        if (reverb) {
            jclass reverbClass = env->GetObjectClass(reverb);
            const jmethodID releaseEffect = env->GetMethodID(reverbClass, "release", "()V");
            if (releaseEffect) {
                env->CallVoidMethod(reverb, releaseEffect);
                check(env, "release reverb");
            }
            env->DeleteLocalRef(reverbClass);
            env->DeleteGlobalRef(reverb);
            reverb = nullptr;
        }
        if (player) {
            jclass playerClass = env->GetObjectClass(player);
            const jmethodID releasePlayer = env->GetMethodID(playerClass, "release", "()V");
            if (releasePlayer) {
                env->CallVoidMethod(player, releasePlayer);
                check(env, "release music player");
            }
            env->DeleteLocalRef(playerClass);
            env->DeleteGlobalRef(player);
            player = nullptr;
        }
    }
};
