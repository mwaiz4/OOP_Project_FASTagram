#pragma once

#include "ui/widgets/Widget.h"

class Account;
class ImageStore;

// A round avatar: the account's picture, or its initials on a colour picked
// from its Id. Clickable like any widget.
class Avatar : public Widget {
public:
    explicit Avatar(ImageStore& images);

    void set_account(const Account* account);
    bool clicked() const;

    void update(float seconds) override;
    void draw() const override;
    bool hit_test(Vector2 point) const override;  // round, not square

    // Draws an avatar without a widget (lists that draw many rows).
    static void paint(ImageStore& images, const Account* account, Vector2 center, float radius,
                      bool ring = false);

private:
    ImageStore& images_;
    const Account* account_;  // not owned
    bool clicked_;
};
