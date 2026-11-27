#pragma once

namespace Network::Paris::Voice
{
    bool IsPanelVisible();
    bool IsMicrophoneEnabled();
    void Toggle();
    void Receive(const BYTE* packet, int size);
    void Update();
}

