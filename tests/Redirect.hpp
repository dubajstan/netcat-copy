#pragma once

#include <cstdio>
#include <unistd.h>

class Redirect {
public:
    Redirect(int target, int source) : target_{target}, saved_{::dup(target)} {
        std::fflush(stdout);
        ::dup2(source, target_);
    }
    ~Redirect() {
        ::dup2(saved_, target_);
        ::close(saved_);
    }
    Redirect(const Redirect&) = delete;
    Redirect& operator=(const Redirect&) = delete;

private:
    int target_;
    int saved_;
};
