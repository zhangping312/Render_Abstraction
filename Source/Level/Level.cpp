//***************************************************************************************
// Level.cpp
//***************************************************************************************

#include "Level/Level.hpp"
#include "Core/Application.hpp"

namespace Framework
{
    uint32 Level::GetClientWidth() const
    {
        return m_App ? m_App->GetClientWidth() : 0;
    }

    uint32 Level::GetClientHeight() const
    {
        return m_App ? m_App->GetClientHeight() : 0;
    }

    float Level::GetAspectRatio() const
    {
        return m_App ? m_App->GetAspectRatio() : 1.0f;
    }

} // namespace Framework
