#ifndef BUTTON_H
#define BUTTON_H

#include "StdTypes.h"

class ApplicationController;
class Button
{
public:
    Button(TOUCH id, ApplicationController* app);
    void checkState();
    void setPressed(bool pressed);
    BUTTON_STATE buttonState();
    long holdingTime();

private:
    ApplicationController* m_app;
    TOUCH m_id;
    BUTTON_STATE m_buttonState;
    bool m_buttonSignalHigh;
    long m_buttonSignalHighStartTime;
    long m_buttonSignalHighTime;
    bool m_buttonSignalHandling;
};

#endif // BUTTON_H
