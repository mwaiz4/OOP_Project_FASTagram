#pragma once

// A picture held as raw RGBA pixels (C3). Picture owns its pixel buffer, so it
// follows the rule of five: copies duplicate the pixels (deep copy), moves
// steal them, and the destructor releases them. The editor crops and filters a
// copy, so the original is never damaged and Cancel costs nothing.
class Picture {
public:
    static constexpr int kChannels = 4;  // R, G, B, A

    Picture();
    Picture(int width, int height);                              // transparent black
    Picture(int width, int height, const unsigned char* rgba);   // copies rgba
    ~Picture();

    Picture(const Picture& other);
    Picture& operator=(const Picture& other);
    Picture(Picture&& other) noexcept;
    Picture& operator=(Picture&& other) noexcept;

    int width() const;
    int height() const;
    bool empty() const;
    int byte_size() const;

    const unsigned char* data() const;
    unsigned char* data();
    unsigned char* pixel(int x, int y);              // 4 bytes
    const unsigned char* pixel(int x, int y) const;

    // Square crop. offset 0..1 slides the square along the longer side.
    Picture cropped_square(float offset) const;
    Picture cropped(int x, int y, int width, int height) const;
    // Shrinks so the longest side is at most max_side (never enlarges).
    Picture limited_to(int max_side) const;
    Picture resized(int width, int height) const;
    // Makes everything outside the inscribed circle transparent (avatars).
    Picture circle_masked() const;

private:
    void release();

    int width_;
    int height_;
    unsigned char* pixels_;  // owned; new[]-ed in the constructors
};
