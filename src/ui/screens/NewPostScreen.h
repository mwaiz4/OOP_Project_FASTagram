#pragma once

#include "core/Picture.h"
#include "models/Post.h"
#include "ui/VideoPlayer.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Chip.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Slider.h"
#include "ui/widgets/TextBox.h"

#include <string>
#include "core/Array.h"

// 04 · New post (C1-C4). Choose the kind, pick a picture (drop a file on the
// window, browse for one, take one with the camera or choose from the app's
// image folder), crop it square, stack filters, write the caption and
// publish. Video posts take a video file and show it playing before sharing. The editor works on deep copies of
// one picture; Cancel simply drops them. PostFactory decides the class.
class NewPostScreen : public Screen {
public:
    NewPostScreen(AppContext& ctx, ScreenManager& screens);
    ~NewPostScreen() override;  // releases the preview texture

    std::string title() const override;
    void on_show() override;
    void on_hide() override;  // turns the camera off
    void update(float seconds) override;
    void draw() const override;

    void select_kind(PostType kind);

private:
    static constexpr int kFilters = 4;

    bool uses_picture() const;
    bool uses_media() const;  // a picture or a video
    void start_camera();
    void stop_camera();
    void capture();
    void browse();
    void load_video(const std::string& path);
    void clear_video();
    void update_media(float seconds);
    void load_picture(const std::string& path);
    void clear_picture();
    Picture process(const Picture& source) const;
    void refresh_preview();
    void add_to_carousel();
    void publish();
    void reset_form();
    std::string next_stem();

    PostType kind_;
    Array<Chip> kind_chips_;
    Array<PostType> chip_kinds_;

    Picture original_;   // deep copy of the chosen picture (at most 1080 px)
    Picture small_;      // smaller copy for the live preview
    Texture2D preview_;  // owned GPU copy of the processed preview
    bool preview_dirty_;
    Slider crop_;
    Array<Chip> filter_chips_;
    bool filter_on_[kFilters];
    float strengths_[kFilters];
    int active_filter_;
    Slider strength_slider_;
    Button cancel_picture_;
    Button add_picture_;
    Array<std::string> art_;
    Array<Rectangle> art_rects_;
    Array<Picture> carousel_;  // processed pictures waiting to be published

    VideoPlayer camera_;       // live camera preview
    bool camera_on_;
    Button take_photo_;
    Button browse_;
    Button capture_;
    Button close_camera_;

    VideoPlayer clip_;         // the chosen video, playing silently
    std::string video_path_;   // where it is on the computer
    Picture poster_;           // its first frame
    int video_ms_;
    Button remove_video_;

    TextBox caption_;
    TextBox text_;
    TextBox question_;
    TextBox options_[4];
    TextBox title_;
    TextBox item_;
    TextBox place_;
    Array<Chip> lost_found_;
    bool found_;
    Button share_;

    ScrollView scroll_;
    Rectangle preview_rect_;
    float art_label_y_;
    float crop_label_y_;
    float strength_label_y_;
    int counter_;
};
