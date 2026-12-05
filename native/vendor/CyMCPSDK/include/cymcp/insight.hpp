#pragma once

// Link CyMCP::Insight to use the SDK's instrumentation policy in a host application.
// Disabled builds need neither CyInsightLib headers nor its runtime. Arguments to
// these macros are not evaluated when disabled; keep them free of side effects.
#ifndef CYMCP_INSIGHT_ENABLED
#define CYMCP_INSIGHT_ENABLED 0
#endif

#if CYMCP_INSIGHT_ENABLED
#include <CyInsightLib/Macros.hpp>
static_assert(CYINSIGHTLIB_ENABLED, "Use a CyInsightLib runtime with CYINSIGHTLIB_ENABLED=ON");
#define CYMCP_INSIGHT_FUNCTION() CYI_FUNCTION()
#define CYMCP_INSIGHT_SCOPE(name) CYI_SCOPE(name)
#define CYMCP_INSIGHT_THREAD_NAME(name) CYI_THREAD_NAME(name)
#define CYMCP_INSIGHT_FRAME_BEGIN(frame) CYI_FRAME_BEGIN(frame)
#define CYMCP_INSIGHT_FRAME_END() CYI_FRAME_END()
#define CYMCP_INSIGHT_EVENT(name) CYI_EVENT(name)
#define CYMCP_INSIGHT_LOG(level, category, message) CYI_LOG(level, category, message)
#define CYMCP_INSIGHT_COUNTER_DEFINE(id, name, unit) CYI_COUNTER_DEFINE(id, name, unit)
#define CYMCP_INSIGHT_COUNTER_ADD(id, value) CYI_COUNTER_ADD(id, value)
#define CYMCP_INSIGHT_VALUE_DEFINE(id, name, unit, type) CYI_VALUE_DEFINE(id, name, unit, type)
#define CYMCP_INSIGHT_VALUE_SET(id, value) CYI_VALUE_SET(id, value)
#else
#define CYMCP_INSIGHT_FUNCTION() ((void)0)
#define CYMCP_INSIGHT_SCOPE(...) ((void)0)
#define CYMCP_INSIGHT_THREAD_NAME(...) ((void)0)
#define CYMCP_INSIGHT_FRAME_BEGIN(...) ((void)0)
#define CYMCP_INSIGHT_FRAME_END() ((void)0)
#define CYMCP_INSIGHT_EVENT(...) ((void)0)
#define CYMCP_INSIGHT_LOG(...) ((void)0)
#define CYMCP_INSIGHT_COUNTER_DEFINE(...) static_assert(true, "")
#define CYMCP_INSIGHT_COUNTER_ADD(...) ((void)0)
#define CYMCP_INSIGHT_VALUE_DEFINE(...) static_assert(true, "")
#define CYMCP_INSIGHT_VALUE_SET(...) ((void)0)
#endif
