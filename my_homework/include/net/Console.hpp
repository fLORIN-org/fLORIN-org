#pragma once

namespace net
{
    // На Windows включает UTF-8 в консоли (чтобы корректно работала кириллица), на Linux ничего не делает
    void setupConsole();
}
