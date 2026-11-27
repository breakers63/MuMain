#pragma once

// Account slot IDs stay unchanged on the wire. Only their five-place display position is paged.
namespace CharacterSelection::Pages
{
inline constexpr int SlotsPerPage = 5;
inline constexpr int SlotCount = 10;
inline constexpr int PageCount = SlotCount / SlotsPerPage;
inline int Current = 0;
inline constexpr bool ValidSlot(int slot) { return slot >= 0 && slot < SlotCount; }
inline constexpr int DisplaySlot(int slot) { return slot % SlotsPerPage; }
inline constexpr int PageForSlot(int slot) { return slot / SlotsPerPage; }
inline bool IsVisible(int slot) { return ValidSlot(slot) && PageForSlot(slot) == Current; }
inline void Set(int page) { if (page >= 0 && page < PageCount) Current = page; }
}
