#pragma once

#include <string>

class RHIShader
{
public:
    explicit RHIShader(const std::string& name);
    const std::string& GetName() const { return name_; }

private:
    std::string name_;
};
