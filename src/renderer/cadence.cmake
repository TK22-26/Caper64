# Use the hash-checked RT64 inputs loaded by CMakeLists.txt. Keep RT64's
# command recording and frame ownership, replacing only queue scheduling.
function(caper_region start end replacement)
    string(FIND "${source}" "${start}" a)
    string(FIND "${source}" "${end}" b)
    if(a LESS 0 OR b LESS_EQUAL a)
        message(FATAL_ERROR "Cannot find RT64 queue boundary ${start} .. ${end}")
    endif()
    string(SUBSTRING "${source}" 0 ${a} prefix)
    string(SUBSTRING "${source}" ${b} -1 suffix)
    set(source "${prefix}${replacement}${suffix}" PARENT_SCOPE)
endfunction()

# The two queues release each other once the first sample is ready. Keep
# separate images for the two sets of counters. Otherwise an early producer
# must wait for each previous image and RT64 drops the next scene's first pose.
set(cadence_include "#include \"cadence.hpp\"\n")
string(PREPEND source "${cadence_include}")
string(REPLACE "                ext.presentQueue->waitForPresentId(workload.presentId);"
[=[                const auto queuedAt = std::chrono::steady_clock::now();
                ext.presentQueue->waitForPresentId(workload.presentId);
                const auto waitUs = std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - queuedAt).count();]=] source "${source}")
caper_region("        int64_t logicalTicks = 0;" "        while (threadsRunning) {\n            {\n                std::unique_lock<std::mutex> cursorLock"
[=[        caper::motion::Cadence cadence;
        caper::motion::Budget budget;
        int processCursor = -1;
]=])
caper_region("                    const bool resetTicks =" "                // Get the current and previous set of frame counters."
[=[                }
                const uint32_t original = generateInterpolatedFrames ? workload.viOriginalRate : 0;
                const uint32_t effective = budget.begin(original, workloadConfig.targetRate);
                const uint32_t displayFrames = cadence.begin(original, effective, waitUs);
                generateInterpolatedFrames = generateInterpolatedFrames && displayFrames > 1;
                if (generateInterpolatedFrames) deltaTimeMs = 1.f / float(effective);
                else if (workload.viOriginalRate) deltaTimeMs = 1.f / float(workload.viOriginalRate);

                {
                    std::scoped_lock<std::mutex> lock(ext.sharedResources->configurationMutex);
                    ext.sharedResources->viOriginalRate = workload.viOriginalRate;
                    ext.sharedResources->targetRate = effective;
                }

]=])

caper_region("                if ((requiredFrames > 0) && (interpolatedTargets.size()" "                const int64_t originalTimeMicro"
[=[                const uint32_t bank = ext.sharedResources->interpolatedFramesIndex;
                if (requiredFrames) {
                    std::scoped_lock<std::mutex> lock(ext.sharedResources->interpolatedMutex);
                    if (interpolatedTargets.size() < 2U * requiredFrames)
                        interpolatedTargets.resize(2U * requiredFrames);
                    for (uint32_t i = 0; i < requiredFrames; ++i) {
                        auto &slot = interpolatedTargets[2U * i + bank];
                        if (!slot) slot = std::make_unique<RenderTarget>(interpolationTargetKey.address,
                            Framebuffer::Type::Color, RenderMultisampling(), usesHDR);
                    }
                }

]=])

# Leave the final sample intact under load. Skip only expired intermediate
# poses. A dropped sample still consumes its place in the source timeline.
caper_region("                const int64_t originalTimeMicro" "                    else if (workload.paused) {"
[=[                const int64_t window = workload.viOriginalRate ? 1000000 / workload.viOriginalRate : 0;
                bool skippedFrames = false;
                uint32_t targetIndex = 0;
                uint32_t framesRendered = 0;
                int64_t renderTimeTotalMicro = 0;
                for (uint32_t frame = 0; frame < displayFrames; ++frame) {
                    RenderTarget *overrideTarget = nullptr;
                    uint32_t overrideModifier = 0;
                    if (generateInterpolatedFrames) {
                        const float alpha = cadence.sample();
                        if (frame > 0 && frame + 1 < displayFrames) {
                            const auto elapsed = waitUs + workloadTimer.elapsedMicroseconds();
                            const auto cost = renderTimeTotalMicro / framesRendered;
                            // Reserve time for the endpoint and the first image
                            // of the next scene so simulation can service audio.
                            if (elapsed > alpha * window || elapsed + 3 * cost > window) {
                                skippedFrames = true;
                                continue;
                            }
                        }
                        prevFrameWeight = frame ? curFrameWeight : 0.f;
                        curFrameWeight = alpha;
                        if (usingMSAA || frame > 0) {
                            const uint32_t slot = 2U * targetIndex++ + bank;
                            overrideTarget = interpolatedTargets[slot].get();
                            overrideModifier = slot + 1;
                        }
                    }
]=])
caper_region("                        {\n                            std::scoped_lock<std::mutex> cursorLock(cursorMutex);\n                            skipWorkloadNow" "                        // Add the amount of display ticks"
[=[                        {
                            std::scoped_lock<std::mutex> lock(ext.sharedResources->interpolatedMutex);
                            ++curFrameCounters.available;
                        }

]=])
caper_region("                        // Add the amount of display ticks" "                    framesRendered++;"
[=[                        ext.sharedResources->interpolatedCondition.notify_all();
                    }
]=])
string(REPLACE "if (skippedFrames && !skipWorkloadNow)"
    "budget.record(renderTimeTotalMicro, framesRendered);\n                if (skippedFrames)" source "${source}")
if(NOT source MATCHES "const auto waitUs" OR NOT source MATCHES "budget.record" OR
   source MATCHES "frameReduction|skipWorkloadNow|displayTicks|logicalTicks")
    message(FATAL_ERROR "Unexpected RT64 interpolation scheduler")
endif()

set(caper_timed_worker "${source}")
set(source "${cadence_include}${caper_presenter_source}")
string(REPLACE "        uint32_t targetRate;" "        uint32_t targetRate, requestedRate;" source "${source}")
string(REPLACE "            targetRate = ext.sharedResources->targetRate;"
[=[            targetRate = ext.sharedResources->targetRate;
            requestedRate = refreshRate == UserConfiguration::RefreshRate::Manual
                ? ext.sharedResources->userConfig.refreshRateTarget : ext.sharedResources->swapChainRate;]=] source "${source}")
string(REPLACE "        InterpolatedFrameCounters &frameCounters = ext.sharedResources->interpolatedFrames[ext.sharedResources->interpolatedFramesIndex];\n\n        // TODO"
[=[        const uint32_t bank = ext.sharedResources->interpolatedFramesIndex;
        InterpolatedFrameCounters &frameCounters = ext.sharedResources->interpolatedFrames[bank];

        // TODO]=] source "${source}")
string(REPLACE "            uint32_t frameCountersNextPresented = 0;"
[=[            // A newly queued scene owns the next display interval. Keep
            // the first and final images, but release superseded samples.
            if (batch && i > 0 && i + 1 < framesToPresent) {
                bool newer = false;
                {
                    std::scoped_lock<std::mutex> lock(cursorMutex);
                    for (auto j = threadCursor; j != writeCursor; j = (j + 1) % presents.size()) {
                        if (!presents[j].paused && presents[j].workloadId > present.workloadId) {
                            newer = true;
                            break;
                        }
                    }
                }
                if (newer) {
                    std::scoped_lock<std::mutex> lock(ext.sharedResources->interpolatedMutex);
                    const int last = int(frameCounters.available) - int(usingMSAA);
                    i = std::max(i, std::min(framesToPresent - 1, last));
                }
            }
            uint32_t frameCountersNextPresented = 0;]=] source "${source}")
string(REPLACE "frameCountersNextPresented = frameCounters.presented + 1;"
    "frameCountersNextPresented = targetIndex + 1;" source "${source}")
string(REPLACE "colorTarget = ext.sharedResources->interpolatedColorTargets[targetIndex].get();"
[=[lastSlot = 2U * targetIndex + bank;
                    colorTarget = ext.sharedResources->interpolatedColorTargets[lastSlot].get();]=] source "${source}")
string(REPLACE "                presentTimestamp = Timer::current();"
[=[                const auto now = Timer::current();
                const bool pacing = !present.paused && viOriginalRate && targetRate > viOriginalRate;
                presentTimestamp = pacing ? caper::motion::anchor(presentTimestamp, now,
                    std::chrono::duration_cast<Timestamp::duration>(std::chrono::nanoseconds(1000000000 / targetRate))) : now;]=]
    source "${source}")
string(REPLACE "if ((presentTimestamp != Timestamp()) && (targetRate > 0) && (targetRate > viOriginalRate))"
    "if (!present.paused && viOriginalRate && (presentTimestamp != Timestamp()) && targetRate > viOriginalRate)"
    source "${source}")
string(REPLACE "                presentProfiler.logAndRestart();"
[=[                static thread_local caper::motion::PresentSample sample;
                sample.record(swapChainValid && !present.paused && viOriginalRate && targetRate ? requestedRate : 0);
                presentProfiler.logAndRestart();]=] source "${source}")
if(NOT source MATCHES "const uint32_t bank" OR NOT source MATCHES "motion::anchor" OR
   NOT source MATCHES "lastSlot = 2U" OR NOT source MATCHES "if .newer.")
    message(FATAL_ERROR "Cannot synchronize RT64 presentation")
endif()
set(caper_presenter_source "${source}")
set(source "${caper_timed_worker}")
