#pragma once

#include "core/Picture.h"
#include "models/Post.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Chip.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Slider.h"
#include "ui/widgets/TextBox.h"

#include <string>
#include <vector>

// 04 · New post (C1-C4). Choose the kind, pick a picture (drop a file on the
// window or choose from the app's image folder), crop it square, stack
// filters, write the caption and publish. The editor works on deep copies of
// one picture; Cancel simply drops them. PostFactory decides the class.
class NewPostScreen : public Screen {
public:
    NewPostScreen(AppContext& ctx, ScreenManager& screens);
    ~NewPostScreen() override;  // releases the preview texture

    std::string title() const override;
    void on_show() override;
    void update(float seconds) override;
    void draw() const override;

    void select_kind(PostType kind);

private:
    static constexpr int kFilters = 4;

    bool uses_picture() const;
    void load_picture(const std::string& path);
    void clear_picture();
    Picture process(const Picture& source) const;
    void refresh_preview();
    void add_to_carousel();
    void publish();
    void reset_form();
    std::string next_stem();

    PostType kind_;
    std::vector<Chip> kind_chips_;
    std::vector<PostType> chip_kinds_;

    Picture original_;   // deep copy of the chosen picture (at most 1080 px)
    Picture small_;      // smaller copy for the live preview
    Texture2D preview_;  // owned GPU copy of the processed preview
    bool preview_dirty_;
    Slider crop_;
    std::vector<Chip> filter_chips_;
    bool filter_on_[kFilters];
    float strengths_[kFilters];
    int active_filter_;
    Slider strength_slider_;
    Button cancel_picture_;
    Button add_picture_;
    std::vector<std::string> art_;
    std::vector<Rectangle> art_rects_;
    std::vector<Picture> carousel_;  // processed pictures waiting to be published

    TextBox caption_;
    TextBox text_;
    TextBox question_;
    TextBox options_[4];
    TextBox title_;
    TextBox item_;
    TextBox place_;
    std::vector<Chip> lost_found_;
    bool found_;
    Button share_;

    ScrollView scroll_;
    Rectangle preview_rect_;
    float art_label_y_;
    float crop_label_y_;
    float strength_label_y_;
    int counter_;
};
