#include "Button.h"
#include "ApplicationController.h"

Button::Button(TOUCH id,ApplicationController* app) :
    m_app(app),
    m_id(id),
    m_buttonState(BUTTON_NOMAL),
    m_buttonSignalHigh(false),
    m_buttonSignalHighStartTime(0),
    m_buttonSignalHighTime(0),
    m_buttonSignalHandling(false)
{

}

void Button::checkState() {
    bool touchPressed = m_app->isButtonPressed(m_id);
    setPressed(touchPressed);

    if(m_buttonSignalHigh)
    {
        if(!m_buttonSignalHandling) {
            m_buttonSignalHighStartTime = m_app->getSystemTime();
            m_buttonSignalHandling = true;
            m_buttonState = BUTTON_PRESS;
        } else {
            m_buttonSignalHighTime = m_app->getSystemTime() - m_buttonSignalHighStartTime;
            if(m_buttonSignalHighTime >30) {
                if(m_buttonState == BUTTON_PRESS) {
                    m_buttonState = BUTTON_HOLD;
                    m_app->petDetected(m_id,m_buttonSignalHighTime);
                }
            }
        }
    } else {
        if(m_buttonSignalHandling) {
            m_buttonSignalHighTime = m_app->getSystemTime() - m_buttonSignalHighStartTime;
            m_buttonSignalHandling = false;
        }
        m_buttonState = BUTTON_NOMAL;
    }
}

void Button::setPressed(bool pressed) {
    m_buttonSignalHigh = pressed;
}

BUTTON_STATE Button::buttonState() {
    return m_buttonState;
}

long Button::holdingTime() {
    return m_buttonSignalHighTime;
}
