#include <jni.h>

#include "../gnss/GnssEngine.h"
#include "../gnss/GnssTypes.h"

#include <algorithm>
#include <cstdint>
#include <mutex>
#include <vector>

namespace {

std::mutex gRegistryMutex;

gnss::GnssEngine* engineFromHandle(jlong handle) {
    if (handle == 0) {
        return nullptr;
    }
    return reinterpret_cast<gnss::GnssEngine*>(handle);
}

bool copyIntArray(JNIEnv* env, jintArray array, std::vector<int>& out, jsize expected) {
    if (array == nullptr || env->GetArrayLength(array) < expected) {
        return false;
    }
    out.resize(static_cast<std::size_t>(expected));
    if (expected > 0) {
        env->GetIntArrayRegion(array, 0, expected, reinterpret_cast<jint*>(out.data()));
        if (env->ExceptionCheck()) {
            return false;
        }
    }
    return true;
}

bool copyFloatArray(JNIEnv* env, jfloatArray array, std::vector<float>& out, jsize expected) {
    if (array == nullptr || env->GetArrayLength(array) < expected) {
        return false;
    }
    out.resize(static_cast<std::size_t>(expected));
    if (expected > 0) {
        env->GetFloatArrayRegion(array, 0, expected, out.data());
        if (env->ExceptionCheck()) {
            return false;
        }
    }
    return true;
}

bool copyDoubleArray(JNIEnv* env, jdoubleArray array, std::vector<double>& out, jsize expected) {
    if (array == nullptr || env->GetArrayLength(array) < expected) {
        return false;
    }
    out.resize(static_cast<std::size_t>(expected));
    if (expected > 0) {
        env->GetDoubleArrayRegion(array, 0, expected, out.data());
        if (env->ExceptionCheck()) {
            return false;
        }
    }
    return true;
}

}  // namespace

extern "C" JNIEXPORT jlong JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeCreate(JNIEnv* /* env */, jobject /* thiz */) {
    try {
        return reinterpret_cast<jlong>(new gnss::GnssEngine());
    } catch (...) {
        return 0;
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeDestroy(JNIEnv* /* env */,
                                                           jobject /* thiz */,
                                                           jlong handle) {
    std::lock_guard<std::mutex> lock(gRegistryMutex);
    gnss::GnssEngine* engine = engineFromHandle(handle);
    delete engine;
}

extern "C" JNIEXPORT void JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeStartSession(JNIEnv* /* env */,
                                                                jobject /* thiz */,
                                                                jlong handle,
                                                                jlong sessionId) {
    gnss::GnssEngine* engine = engineFromHandle(handle);
    if (engine == nullptr) {
        return;
    }
    try {
        engine->startSession(static_cast<int64_t>(sessionId));
    } catch (...) {
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeStopSession(JNIEnv* /* env */,
                                                               jobject /* thiz */,
                                                               jlong handle) {
    gnss::GnssEngine* engine = engineFromHandle(handle);
    if (engine == nullptr) {
        return;
    }
    try {
        engine->stopSession();
    } catch (...) {
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeResetSession(JNIEnv* /* env */,
                                                                jobject /* thiz */,
                                                                jlong handle) {
    gnss::GnssEngine* engine = engineFromHandle(handle);
    if (engine == nullptr) {
        return;
    }
    try {
        engine->resetSession();
    } catch (...) {
    }
}

// Batch format, one call per GnssStatus callback:
// count observations, parallel arrays of equal length.
// carrierFrequencyHz is ignored unless flags bit 3 is set.
// flags: bit0 usedInFix, bit1 ephemeris, bit2 almanac, bit3 has carrier frequency.
extern "C" JNIEXPORT jboolean JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeUpdateSnapshot(JNIEnv* env,
                                                                  jobject /* thiz */,
                                                                  jlong handle,
                                                                  jlong sessionId,
                                                                  jlong timestampNs,
                                                                  jint count,
                                                                  jintArray constellations,
                                                                  jintArray svids,
                                                                  jfloatArray azimuthDeg,
                                                                  jfloatArray elevationDeg,
                                                                  jfloatArray cn0DbHz,
                                                                  jdoubleArray carrierFrequencyHz,
                                                                  jintArray flags) {
    gnss::GnssEngine* engine = engineFromHandle(handle);
    if (engine == nullptr || count < 0 || count > gnss::kMaxObservations) {
        return JNI_FALSE;
    }

    try {
        std::vector<int> constellationValues;
        std::vector<int> svidValues;
        std::vector<float> azimuthValues;
        std::vector<float> elevationValues;
        std::vector<float> cn0Values;
        std::vector<double> frequencyValues;
        std::vector<int> flagValues;
        if (!copyIntArray(env, constellations, constellationValues, count) ||
            !copyIntArray(env, svids, svidValues, count) ||
            !copyFloatArray(env, azimuthDeg, azimuthValues, count) ||
            !copyFloatArray(env, elevationDeg, elevationValues, count) ||
            !copyFloatArray(env, cn0DbHz, cn0Values, count) ||
            !copyDoubleArray(env, carrierFrequencyHz, frequencyValues, count) ||
            !copyIntArray(env, flags, flagValues, count)) {
            return JNI_FALSE;
        }

        std::vector<gnss::SatelliteSignal> observations;
        observations.reserve(static_cast<std::size_t>(count));
        for (jint i = 0; i < count; ++i) {
            gnss::SatelliteSignal signal;
            signal.constellation = constellationValues[static_cast<std::size_t>(i)];
            signal.svid = svidValues[static_cast<std::size_t>(i)];
            signal.azimuthDeg = azimuthValues[static_cast<std::size_t>(i)];
            signal.elevationDeg = elevationValues[static_cast<std::size_t>(i)];
            signal.cn0DbHz = cn0Values[static_cast<std::size_t>(i)];
            const int flag = flagValues[static_cast<std::size_t>(i)];
            signal.usedInFix = (flag & gnss::kFlagUsedInFix) != 0;
            signal.hasEphemeris = (flag & gnss::kFlagHasEphemeris) != 0;
            signal.hasAlmanac = (flag & gnss::kFlagHasAlmanac) != 0;
            if ((flag & gnss::kFlagHasCarrierFrequency) != 0) {
                signal.carrierFrequencyHz = frequencyValues[static_cast<std::size_t>(i)];
            }
            observations.push_back(signal);
        }

        const bool accepted = engine->updateSnapshot(static_cast<int64_t>(sessionId),
                                                     static_cast<int64_t>(timestampNs),
                                                     observations);
        return accepted ? JNI_TRUE : JNI_FALSE;
    } catch (...) {
        return JNI_FALSE;
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeUniqueDetected(JNIEnv* /* env */,
                                                                  jobject /* thiz */,
                                                                  jlong handle) {
    gnss::GnssEngine* engine = engineFromHandle(handle);
    if (engine == nullptr) {
        return 0;
    }
    return engine->getSnapshot().uniqueDetected;
}

extern "C" JNIEXPORT jint JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeUniqueUsed(JNIEnv* /* env */,
                                                              jobject /* thiz */,
                                                              jlong handle) {
    gnss::GnssEngine* engine = engineFromHandle(handle);
    if (engine == nullptr) {
        return 0;
    }
    return engine->getSnapshot().uniqueUsed;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeHasFrame(JNIEnv* /* env */,
                                                            jobject /* thiz */,
                                                            jlong handle) {
    gnss::GnssEngine* engine = engineFromHandle(handle);
    if (engine == nullptr) {
        return JNI_FALSE;
    }
    return engine->getSnapshot().hasFrame ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jlong JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeFrameTimestampNs(JNIEnv* /* env */,
                                                                    jobject /* thiz */,
                                                                    jlong handle) {
    gnss::GnssEngine* engine = engineFromHandle(handle);
    if (engine == nullptr) {
        return 0;
    }
    return engine->getSnapshot().frameTimestampNs;
}

// Copies the filtered presentation view into caller-owned arrays.
// Returns the number of unique satellites written, or -1 on error.
// Nested signals are packed separately; signalOffsets[i] is the start index of
// satellite i in the signal arrays, and signalOffsets[satCount] == signalCount.
extern "C" JNIEXPORT jint JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeCopyView(JNIEnv* env,
                                                            jobject /* thiz */,
                                                            jlong handle,
                                                            jint constellationMask,
                                                            jboolean usedOnly,
                                                            jint sortMode,
                                                            jintArray satConstellation,
                                                            jintArray satSvid,
                                                            jfloatArray satAzimuth,
                                                            jfloatArray satElevation,
                                                            jfloatArray satCn0,
                                                            jdoubleArray satFrequencyHz,
                                                            jintArray satFlags,
                                                            jfloatArray satSkyX,
                                                            jfloatArray satSkyY,
                                                            jintArray signalOffsets,
                                                            jintArray sigConstellation,
                                                            jintArray sigSvid,
                                                            jfloatArray sigAzimuth,
                                                            jfloatArray sigElevation,
                                                            jfloatArray sigCn0,
                                                            jdoubleArray sigFrequencyHz,
                                                            jintArray sigFlags) {
    gnss::GnssEngine* engine = engineFromHandle(handle);
    if (engine == nullptr) {
        return -1;
    }

    try {
        gnss::ViewFilter filter;
        filter.constellationMask = static_cast<unsigned>(constellationMask);
        filter.usedOnly = usedOnly == JNI_TRUE;
        switch (sortMode) {
            case 1:
                filter.sort = gnss::SortMode::Cn0;
                break;
            case 2:
                filter.sort = gnss::SortMode::Elevation;
                break;
            case 3:
                filter.sort = gnss::SortMode::Svid;
                break;
            default:
                filter.sort = gnss::SortMode::Default;
                break;
        }

        const std::vector<gnss::Satellite> view = engine->getFilteredView(filter);
        const jsize satCapacity = satConstellation == nullptr ? 0 : env->GetArrayLength(satConstellation);
        const jint satCount = static_cast<jint>(std::min(view.size(), static_cast<std::size_t>(satCapacity)));

        int signalCount = 0;
        for (jint i = 0; i < satCount; ++i) {
            signalCount += static_cast<int>(view[static_cast<std::size_t>(i)].signals.size());
        }
        const jsize signalCapacity = sigConstellation == nullptr ? 0 : env->GetArrayLength(sigConstellation);
        if (signalCount > signalCapacity) {
            signalCount = signalCapacity;
        }

        std::vector<jint> constellations(static_cast<std::size_t>(satCount));
        std::vector<jint> svids(static_cast<std::size_t>(satCount));
        std::vector<jfloat> azimuths(static_cast<std::size_t>(satCount));
        std::vector<jfloat> elevations(static_cast<std::size_t>(satCount));
        std::vector<jfloat> cn0s(static_cast<std::size_t>(satCount));
        std::vector<jdouble> frequencies(static_cast<std::size_t>(satCount));
        std::vector<jint> satFlagValues(static_cast<std::size_t>(satCount));
        std::vector<jfloat> skyX(static_cast<std::size_t>(satCount));
        std::vector<jfloat> skyY(static_cast<std::size_t>(satCount));
        std::vector<jint> offsets(static_cast<std::size_t>(satCount) + 1);

        std::vector<jint> sigConstellations;
        std::vector<jint> sigSvids;
        std::vector<jfloat> sigAzimuths;
        std::vector<jfloat> sigElevations;
        std::vector<jfloat> sigCn0s;
        std::vector<jdouble> sigFrequencies;
        std::vector<jint> sigFlagValues;
        sigConstellations.reserve(static_cast<std::size_t>(signalCount));

        int writtenSignals = 0;
        for (jint i = 0; i < satCount; ++i) {
            const gnss::Satellite& sat = view[static_cast<std::size_t>(i)];
            offsets[static_cast<std::size_t>(i)] = writtenSignals;
            constellations[static_cast<std::size_t>(i)] = sat.key.constellation;
            svids[static_cast<std::size_t>(i)] = sat.key.svid;
            azimuths[static_cast<std::size_t>(i)] = sat.azimuthDeg;
            elevations[static_cast<std::size_t>(i)] = sat.elevationDeg;
            cn0s[static_cast<std::size_t>(i)] = sat.cn0Valid ? sat.cn0DbHz : NAN;
            frequencies[static_cast<std::size_t>(i)] =
                sat.carrierFrequencyHz.has_value() ? *sat.carrierFrequencyHz : 0.0;
            int flag = 0;
            if (sat.usedInFix) flag |= gnss::kFlagUsedInFix;
            if (sat.hasEphemeris) flag |= gnss::kFlagHasEphemeris;
            if (sat.hasAlmanac) flag |= gnss::kFlagHasAlmanac;
            if (sat.carrierFrequencyHz.has_value()) flag |= gnss::kFlagHasCarrierFrequency;
            if (sat.geometryValid) flag |= (1 << 4);
            if (sat.cn0Valid) flag |= (1 << 5);
            satFlagValues[static_cast<std::size_t>(i)] = flag;
            skyX[static_cast<std::size_t>(i)] = sat.skyX;
            skyY[static_cast<std::size_t>(i)] = sat.skyY;

            for (const gnss::SatelliteSignal& signal : sat.signals) {
                if (writtenSignals >= signalCount) {
                    break;
                }
                sigConstellations.push_back(signal.constellation);
                sigSvids.push_back(signal.svid);
                sigAzimuths.push_back(signal.azimuthDeg);
                sigElevations.push_back(signal.elevationDeg);
                sigCn0s.push_back(signal.cn0DbHz);
                sigFrequencies.push_back(signal.carrierFrequencyHz.has_value() ? *signal.carrierFrequencyHz
                                                                              : 0.0);
                int signalFlag = 0;
                if (signal.usedInFix) signalFlag |= gnss::kFlagUsedInFix;
                if (signal.hasEphemeris) signalFlag |= gnss::kFlagHasEphemeris;
                if (signal.hasAlmanac) signalFlag |= gnss::kFlagHasAlmanac;
                if (signal.carrierFrequencyHz.has_value()) signalFlag |= gnss::kFlagHasCarrierFrequency;
                sigFlagValues.push_back(signalFlag);
                ++writtenSignals;
            }
        }
        offsets[static_cast<std::size_t>(satCount)] = writtenSignals;

        auto setInts = [&](jintArray array, const std::vector<jint>& values) {
            if (array != nullptr && !values.empty()) {
                env->SetIntArrayRegion(array, 0, static_cast<jsize>(values.size()), values.data());
            }
        };
        auto setFloats = [&](jfloatArray array, const std::vector<jfloat>& values) {
            if (array != nullptr && !values.empty()) {
                env->SetFloatArrayRegion(array, 0, static_cast<jsize>(values.size()), values.data());
            }
        };
        auto setDoubles = [&](jdoubleArray array, const std::vector<jdouble>& values) {
            if (array != nullptr && !values.empty()) {
                env->SetDoubleArrayRegion(array, 0, static_cast<jsize>(values.size()), values.data());
            }
        };

        setInts(satConstellation, constellations);
        setInts(satSvid, svids);
        setFloats(satAzimuth, azimuths);
        setFloats(satElevation, elevations);
        setFloats(satCn0, cn0s);
        setDoubles(satFrequencyHz, frequencies);
        setInts(satFlags, satFlagValues);
        setFloats(satSkyX, skyX);
        setFloats(satSkyY, skyY);
        if (signalOffsets != nullptr && env->GetArrayLength(signalOffsets) >= satCount + 1) {
            env->SetIntArrayRegion(signalOffsets, 0, satCount + 1, offsets.data());
        }
        setInts(sigConstellation, sigConstellations);
        setInts(sigSvid, sigSvids);
        setFloats(sigAzimuth, sigAzimuths);
        setFloats(sigElevation, sigElevations);
        setFloats(sigCn0, sigCn0s);
        setDoubles(sigFrequencyHz, sigFrequencies);
        setInts(sigFlags, sigFlagValues);
        if (env->ExceptionCheck()) {
            return -1;
        }
        return satCount;
    } catch (...) {
        return -1;
    }
}

extern "C" JNIEXPORT jint JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeCopyHistory(JNIEnv* env,
                                                               jobject /* thiz */,
                                                               jlong handle,
                                                               jint constellation,
                                                               jint svid,
                                                               jlongArray timestampsNs,
                                                               jfloatArray cn0DbHz) {
    gnss::GnssEngine* engine = engineFromHandle(handle);
    if (engine == nullptr || timestampsNs == nullptr || cn0DbHz == nullptr) {
        return -1;
    }
    try {
        const auto history = engine->getSignalHistory(gnss::SatelliteKey{constellation, svid});
        const jsize capacity = std::min(env->GetArrayLength(timestampsNs), env->GetArrayLength(cn0DbHz));
        const jsize count = static_cast<jsize>(std::min(history.size(), static_cast<std::size_t>(capacity)));
        std::vector<jlong> times(static_cast<std::size_t>(count));
        std::vector<jfloat> values(static_cast<std::size_t>(count));
        for (jsize i = 0; i < count; ++i) {
            times[static_cast<std::size_t>(i)] = history[static_cast<std::size_t>(i)].timestampNs;
            values[static_cast<std::size_t>(i)] = history[static_cast<std::size_t>(i)].cn0DbHz;
        }
        if (count > 0) {
            env->SetLongArrayRegion(timestampsNs, 0, count, times.data());
            env->SetFloatArrayRegion(cn0DbHz, 0, count, values.data());
        }
        if (env->ExceptionCheck()) {
            return -1;
        }
        return count;
    } catch (...) {
        return -1;
    }
}

extern "C" JNIEXPORT jfloatArray JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeHistoryStats(JNIEnv* env,
                                                                jobject /* thiz */,
                                                                jlong handle,
                                                                jint constellation,
                                                                jint svid) {
    // Returns [hasData, mean, min, max, sampleCount]
    jfloatArray result = env->NewFloatArray(5);
    if (result == nullptr) {
        return nullptr;
    }
    jfloat values[5] = {0, NAN, NAN, NAN, 0};
    gnss::GnssEngine* engine = engineFromHandle(handle);
    if (engine != nullptr) {
        try {
            const gnss::SignalStats stats =
                engine->getSignalStats(gnss::SatelliteKey{constellation, svid});
            if (stats.hasData) {
                values[0] = 1;
                values[1] = stats.meanDbHz;
                values[2] = stats.minDbHz;
                values[3] = stats.maxDbHz;
                values[4] = static_cast<jfloat>(stats.sampleCount);
            }
        } catch (...) {
        }
    }
    env->SetFloatArrayRegion(result, 0, 5, values);
    return result;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_cppandroid_app_gnss_NativeGnssBridge_nativeIsLocationStale(JNIEnv* /* env */,
                                                                   jobject /* thiz */,
                                                                   jlong locationElapsedNs,
                                                                   jlong nowElapsedNs,
                                                                   jlong thresholdNs) {
    return gnss::isLocationStale(locationElapsedNs, nowElapsedNs, thresholdNs) ? JNI_TRUE : JNI_FALSE;
}
