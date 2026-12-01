#include "ui/screens/NewPostScreen.h"

#include "core/AppError.h"
#include "core/Theme.h"
#include "core/ValidationError.h"
#include "models/Account.h"
#include "models/CarouselPost.h"
#include "models/FilterChain.h"
#include "models/PostFactory.h"
#include "services/AppContext.h"
#include "services/ImageStore.h"
#include "services/PostManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

#include <algorithm>
#include <cmath>

namespace {
const char* const kFilterNames[] = {"Grayscale", "Brightness", "Contrast", "Blur"};
const float kDefaultStrength[] = {1.0f, 0.25f, 0.3f, 0.25f};
} // namespace

NewPostScreen::NewPostScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), kind_(PostType::Photo), preview_{}, preview_dirty_(false), crop_(0.0f, 1.0f, 0.5f),
      active_filter_(-1), strength_slider_(-1.0f, 1.0f, 0.0f), cancel_picture_("Cancel", Button::Style::Outline),
      add_picture_("Add to carousel", Button::Style::Outline), caption_("Write a caption... #tags @people", 200),
      text_("What's on your mind?", 280), question_("Ask a question", 200), title_("Notice title", 80),
      item_("What is it? e.g. Blue water bottle", 60), place_("Where? e.g. Library, 2nd floor", 60),
      found_(false), share_("Share"), preview_rect_{0, 0, 0, 0}, art_label_y_(0.0f), crop_label_y_(0.0f),
      strength_label_y_(0.0f), counter_(0) {
    for (int i = 0; i < kFilters; ++i) {
        filter_on_[i] = false;
        strengths_[i] = kDefaultStrength[i];
        filter_chips_.emplace_back(kFilterNames[i]);
    }
    for (int i = 0; i < 4; ++i) {
        options_[i].set_placeholder("Option " + std::to_string(i + 1) + (i >= 2 ? " (optional)" : ""));
        options_[i].set_max_length(60);
    }
    caption_.set_multiline(true);
    caption_.set_show_counter(true);
    text_.set_multiline(true);
    text_.set_show_counter(true);
    lost_found_.emplace_back("I lost something");
    lost_found_.emplace_back("I found something");
    cancel_picture_.set_font_size(14.0f);
    add_picture_.set_font_size(14.0f);
}

NewPostScreen::~NewPostScreen() {
    if (preview_.id != 0) {
        UnloadTexture(preview_);
    }
}

std::string NewPostScreen::title() const { return "New post"; }

void NewPostScreen::on_show() {
    // The Notice chip exists only for accounts allowed to post notices.
    const Account* me = ctx_.me();
    kind_chips_.clear();
    chip_kinds_ = {PostType::Photo, PostType::Text, PostType::Carousel, PostType::Poll, PostType::LostFound};
    if (me != nullptr && me->can_post_notice()) {
        chip_kinds_.push_back(PostType::Notice);
    }
    for (PostType type : chip_kinds_) {
        kind_chips_.emplace_back(type == PostType::LostFound ? "Lost & Found" :
                                 type == PostType::Photo ? "Photo" : type == PostType::Text ? "Text" :
                                 type == PostType::Carousel ? "Carousel" : type == PostType::Poll ? "Poll" : "Notice");
    }
    art_ = ctx_.images.list("art");
}

void NewPostScreen::select_kind(PostType kind) {
    kind_ = kind;
    if (kind == PostType::Text) {
        text_.focus();
    }
}

bool NewPostScreen::uses_picture() const {
    return kind_ == PostType::Photo || kind_ == PostType::Carousel;
}

std::string NewPostScreen::next_stem() {
    return "p_" + std::to_string(Time::now().seconds()) + "_" + std::to_string(++counter_);
}

void NewPostScreen::load_picture(const std::string& path) {
    screens_.attempt([&]() {
        // Deep copies: the file on disk is never touched by the editor.
        original_ = ctx_.images.load_picture(path).limited_to(1080);
        small_ = original_.limited_to(400);
        crop_.set_value(0.5f);
        preview_dirty_ = true;
    });
}

void NewPostScreen::clear_picture() {
    original_ = Picture();
    small_ = Picture();
    if (preview_.id != 0) {
        UnloadTexture(preview_);
        preview_ = Texture2D{};
    }
    preview_dirty_ = false;
}

Picture NewPostScreen::process(const Picture& source) const {
    // Filters are functors; the chain calls them one after another.
    FilterChain chain;
    if (filter_on_[0]) chain.grayscale(strengths_[0]);
    if (filter_on_[1]) chain.brightness(strengths_[1]);
    if (filter_on_[2]) chain.contrast(strengths_[2]);
    if (filter_on_[3]) chain.blur(strengths_[3]);
    return chain.apply(source.cropped_square(crop_.value()));
}

void NewPostScreen::refresh_preview() {
    if (!preview_dirty_ || small_.empty()) {
        return;
    }
    preview_dirty_ = false;
    const Picture shown = process(small_);
    if (preview_.id != 0) {
        UnloadTexture(preview_);
    }
    Image image{};
    image.data = const_cast<unsigned char*>(shown.data());
    image.width = shown.width();
    image.height = shown.height();
    image.mipmaps = 1;
    image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    preview_ = LoadTextureFromImage(image);  // copies the pixels to the GPU
    SetTextureFilter(preview_, TEXTURE_FILTER_BILINEAR);
}

void NewPostScreen::add_to_carousel() {
    if (original_.empty()) {
        return;
    }
    if (carousel_.size() >= CarouselPost::kMaxImages) {
        screens_.toast("A carousel holds at most 5 pictures");
        return;
    }
    carousel_.push_back(process(original_));
    clear_picture();
    screens_.toast("Picture " + std::to_string(carousel_.size()) + " added");
}

void NewPostScreen::reset_form() {
    clear_picture();
    carousel_.clear();
    for (int i = 0; i < kFilters; ++i) {
        filter_on_[i] = false;
        strengths_[i] = kDefaultStrength[i];
    }
    active_filter_ = -1;
    for (TextBox* box : {&caption_, &text_, &question_, &title_, &item_, &place_}) {
        box->clear();
    }
    for (TextBox& option : options_) {
        option.clear();
    }
}

void NewPostScreen::publish() {
    PostDraft draft;
    draft.type = kind_;
    std::vector<std::string> saved;
    const bool ok = screens_.attempt([&]() {
        switch (kind_) {
        case PostType::Photo:
            if (original_.empty()) {
                throw ValidationError("Pick a picture first: drop one on the window or choose below");
            }
            // The picture is copied into the app's own folder (C2).
            saved.push_back(ctx_.images.save_picture(process(original_), "posts", next_stem()));
            draft.caption = caption_.text();
            break;
        case PostType::Carousel: {
            std::vector<Picture> pictures = carousel_;
            if (!original_.empty()) {
                pictures.push_back(process(original_));
            }
            if (pictures.empty()) {
                throw ValidationError("Add at least one picture to the carousel");
            }
            if (pictures.size() > CarouselPost::kMaxImages) {
                throw ValidationError("A carousel holds at most 5 pictures");
            }
            for (const Picture& picture : pictures) {
                saved.push_back(ctx_.images.save_picture(picture, "posts", next_stem()));
            }
            draft.caption = caption_.text();
            break;
        }
        case PostType::Text:
            draft.caption = text_.text();
            break;
        case PostType::Poll:
            draft.caption = question_.text();
            for (const TextBox& option : options_) {
                draft.options.push_back(option.text());
            }
            break;
        case PostType::Notice:
            draft.title = title_.text();
            draft.caption = caption_.text();
            break;
        case PostType::LostFound:
            draft.item = item_.text();
            draft.place = place_.text();
            draft.found = found_;
            draft.caption = caption_.text();
            break;
        }
        draft.images = saved;
        try {
            ctx_.posts.create_post(draft, ctx_.my_id());  // PostFactory picks the class
        } catch (...) {
            for (const std::string& name : saved) {
                ctx_.images.delete_file(name);  // nothing half-published stays behind
            }
            throw;
        }
    });
    if (ok) {
        reset_form();
        screens_.toast("Shared!");
        screens_.go_tab(Tab::Home);  // back to Home with the feed refreshed
    }
}

void NewPostScreen::update(float seconds) {
    const Rectangle c = content();
    const float x = c.x + 16.0f;
    const float width = c.width - 32.0f;

    if (uses_picture() && IsFileDropped()) {
        FilePathList files = LoadDroppedFiles();
        if (files.count > 0) {
            load_picture(files.paths[0]);
        }
        UnloadDroppedFiles(files);
    }
    refresh_preview();

    scroll_.set_bounds(c);
    scroll_.update(seconds);
    scroll_.begin_input();
    float y = scroll_.content_top() + 12.0f;

    // Kind chips, wrapping onto a second row when needed.
    float chip_x = x;
    for (std::size_t i = 0; i < kind_chips_.size(); ++i) {
        Chip& chip = kind_chips_[i];
        const float w = chip.preferred_width();
        if (chip_x + w > x + width) {
            chip_x = x;
            y += 40.0f;
        }
        chip.set_bounds(Rectangle{chip_x, y, w, 32.0f});
        chip.set_selected(chip_kinds_[i] == kind_);
        chip.update(seconds);
        if (chip.clicked()) {
            select_kind(chip_kinds_[i]);
        }
        chip_x += w + 8.0f;
    }
    y += 46.0f;

    const bool picture = uses_picture();
    preview_rect_ = Rectangle{x, y, width, picture ? width : 0.0f};
    crop_.set_visible(false);
    strength_slider_.set_visible(false);
    cancel_picture_.set_visible(false);
    add_picture_.set_visible(false);
    for (Chip& chip : filter_chips_) chip.set_visible(false);
    art_rects_.clear();

    if (picture) {
        y += width + 12.0f;
        if (!original_.empty()) {
            if (original_.width() != original_.height()) {
                crop_label_y_ = y;
                crop_.set_visible(true);
                crop_.set_bounds(Rectangle{x + 92.0f, y, width - 92.0f, 28.0f});
                crop_.update(seconds);
                if (crop_.changed()) preview_dirty_ = true;
                y += 36.0f;
            }
            float fx = x;
            for (int i = 0; i < kFilters; ++i) {
                Chip& chip = filter_chips_[static_cast<std::size_t>(i)];
                chip.set_visible(true);
                chip.set_selected(filter_on_[i]);
                chip.set_bounds(Rectangle{fx, y, chip.preferred_width(), 32.0f});
                fx += chip.preferred_width() + 8.0f;
                chip.update(seconds);
                if (chip.clicked()) {
                    filter_on_[i] = !filter_on_[i];  // filters stack
                    active_filter_ = filter_on_[i] ? i : -1;
                    if (filter_on_[i]) strength_slider_.set_value(strengths_[i]);
                    preview_dirty_ = true;
                }
            }
            y += 44.0f;
            if (active_filter_ >= 0) {
                strength_label_y_ = y;
                strength_slider_.set_visible(true);
                strength_slider_.set_bounds(Rectangle{x + 92.0f, y, width - 92.0f, 28.0f});
                strength_slider_.update(seconds);
                if (strength_slider_.changed()) {
                    strengths_[active_filter_] = strength_slider_.value();
                    preview_dirty_ = true;
                }
                y += 36.0f;
            }
            cancel_picture_.set_visible(true);
            cancel_picture_.set_bounds(Rectangle{x, y, 110.0f, 36.0f});
            cancel_picture_.update(seconds);
            if (cancel_picture_.clicked()) {
                clear_picture();  // the original was never changed; nothing to undo
            }
            if (kind_ == PostType::Carousel) {
                add_picture_.set_visible(true);
                add_picture_.set_label("Add to carousel (" + std::to_string(carousel_.size()) + "/5)");
                add_picture_.set_bounds(Rectangle{x + 120.0f, y, 200.0f, 36.0f});
                add_picture_.update(seconds);
                if (add_picture_.clicked()) add_to_carousel();
            }
            y += 48.0f;
        }
        art_label_y_ = y;
        y += 24.0f;
        const float thumb = (width - 5.0f * 8.0f) / 6.0f;
        for (std::size_t i = 0; i < art_.size(); ++i) {
            const Rectangle r{x + static_cast<float>(i % 6) * (thumb + 8.0f),
                              y + static_cast<float>(i / 6) * (thumb + 8.0f), thumb, thumb};
            art_rects_.push_back(r);
            if (Input::hover(r)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
            if (Input::clicked(r)) load_picture(ctx_.images.path_of(art_[i]));
        }
        y += static_cast<float>((art_.size() + 5) / 6) * (thumb + 8.0f) + 8.0f;
    }

    std::vector<TextBox*> boxes;
    switch (kind_) {
    case PostType::Photo:
    case PostType::Carousel:
        boxes = {&caption_};
        caption_.set_placeholder("Write a caption... #tags @people");
        break;
    case PostType::Text:
        boxes = {&text_};
        break;
    case PostType::Poll:
        boxes = {&question_, &options_[0], &options_[1], &options_[2], &options_[3]};
        break;
    case PostType::Notice:
        boxes = {&title_, &caption_};
        caption_.set_placeholder("Notice text");
        break;
    case PostType::LostFound: {
        float lx = x;
        for (std::size_t i = 0; i < lost_found_.size(); ++i) {
            Chip& chip = lost_found_[i];
            chip.set_selected((i == 1) == found_);
            chip.set_bounds(Rectangle{lx, y, chip.preferred_width(), 32.0f});
            lx += chip.preferred_width() + 8.0f;
            chip.update(seconds);
            if (chip.clicked()) found_ = i == 1;
        }
        y += 44.0f;
        boxes = {&item_, &place_, &caption_};
        caption_.set_placeholder("Details (optional)");
        break;
    }
    }
    for (TextBox* box : boxes) {
        const bool tall = box == &caption_ || box == &text_;
        const float height = box == &text_ ? 160.0f : tall ? 96.0f : 44.0f;
        box->set_bounds(Rectangle{x, y, width, height});
        box->update(seconds);
        y += height + 12.0f;
    }
    share_.set_bounds(Rectangle{x, y + 4.0f, width, 46.0f});
    share_.update(seconds);
    if (share_.clicked()) {
        publish();
    }
    y += 66.0f;
    scroll_.end_input();
    scroll_.set_content_height(y - scroll_.content_top());
}

void NewPostScreen::draw() const {
    const Theme& theme = Theme::get();
    scroll_.begin_draw();
    for (const Chip& chip : kind_chips_) {
        chip.draw();
    }
    if (uses_picture()) {
        const Rectangle r = preview_rect_;
        if (preview_.id != 0 && !small_.empty()) {
            DrawTexturePro(preview_, Rectangle{0, 0, static_cast<float>(preview_.width), static_cast<float>(preview_.height)},
                           r, Vector2{0, 0}, 0.0f, WHITE);
            // Crop corner marks show the square that will be posted.
            const float m = 22.0f;
            for (int corner = 0; corner < 4; ++corner) {
                const float cx = corner % 2 == 0 ? r.x + 8.0f : r.x + r.width - 8.0f;
                const float cy = corner < 2 ? r.y + 8.0f : r.y + r.height - 8.0f;
                const float dx = corner % 2 == 0 ? m : -m;
                const float dy = corner < 2 ? m : -m;
                DrawLineEx(Vector2{cx, cy}, Vector2{cx + dx, cy}, 3.0f, WHITE);
                DrawLineEx(Vector2{cx, cy}, Vector2{cx, cy + dy}, 3.0f, WHITE);
            }
        } else {
            Paint::panel(r, theme.surface_alt, 14.0f);
            Paint::outline(r, theme.border, 14.0f, 1.5f);
            Icons::draw(Icon::Photo, Vector2{r.x + r.width / 2.0f, r.y + r.height / 2.0f - 20.0f}, 56.0f,
                        theme.text_muted);
            Typography::draw_centered("Drop a picture on the window", Rectangle{r.x, r.y + r.height / 2.0f + 24.0f, r.width, 20.0f},
                                      16.0f, theme.text, true);
            Typography::draw_centered("or choose one from the app's image folder below",
                                      Rectangle{r.x, r.y + r.height / 2.0f + 48.0f, r.width, 18.0f}, 14.0f,
                                      theme.text_muted);
            if (kind_ == PostType::Carousel && !carousel_.empty()) {
                Typography::draw_centered(std::to_string(carousel_.size()) + " picture(s) ready - add more or share",
                                          Rectangle{r.x, r.y + 20.0f, r.width, 18.0f}, 14.0f, theme.accent, true);
            }
        }
        if (crop_.visible()) {
            Typography::draw("Crop", preview_rect_.x, crop_label_y_ + 5.0f, 14.0f, theme.text_muted, true);
            crop_.draw();
        }
        if (filter_chips_[0].visible()) {
            for (const Chip& chip : filter_chips_) chip.draw();
        }
        if (strength_slider_.visible() && active_filter_ >= 0) {
            Typography::draw(kFilterNames[active_filter_], preview_rect_.x, strength_label_y_ + 5.0f, 14.0f,
                             theme.text_muted, true);
            strength_slider_.draw();
        }
        cancel_picture_.draw();
        add_picture_.draw();
        Typography::draw("APP IMAGE FOLDER", preview_rect_.x, art_label_y_ + 2.0f, 12.0f, theme.text_muted, true);
        for (std::size_t i = 0; i < art_rects_.size(); ++i) {
            Paint::picture(ctx_.images, art_[i], art_rects_[i]);
            if (Input::hover(art_rects_[i])) {
                DrawRectangleLinesEx(art_rects_[i], 2.0f, theme.accent);
            }
        }
    }
    if (kind_ == PostType::LostFound) {
        for (const Chip& chip : lost_found_) chip.draw();
    }
    switch (kind_) {
    case PostType::Photo:
    case PostType::Carousel: caption_.draw(); break;
    case PostType::Text: text_.draw(); break;
    case PostType::Poll:
        question_.draw();
        for (const TextBox& option : options_) option.draw();
        break;
    case PostType::Notice:
        title_.draw();
        caption_.draw();
        break;
    case PostType::LostFound:
        item_.draw();
        place_.draw();
        caption_.draw();
        break;
    }
    share_.draw();
    scroll_.end_draw();
    scroll_.draw();
}
