#pragma once

#include "raylib.h"

// Every icon of section 8, drawn in code from lines, circles and rings so it
// can be tinted to any colour and stays sharp at any size.
enum class Icon {
    Home, Search, Plus, Bell, User, Heart, Comment, Send, Bookmark, Back, Close, Gear,
    Dots, Check, Pin, Calendar, Megaphone, Users, Photo, ChevronLeft, ChevronRight, Lock,
    Trash, Edit, Moon, Play, Pause, Shutter, Video, Speaker, SpeakerOff
};

class Icons {
public:
    static void draw(Icon icon, Vector2 center, float size, Color color, bool filled = false);
    // The app mark: a camera-lens ring around the letter F.
    static void draw_logo(Vector2 center, float size, Color ring, Color letter);
};
