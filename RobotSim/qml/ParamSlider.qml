// ParamSlider.qml
import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12

RowLayout {
    id: control
    property string label: ""
    property int paramIndex: -1
    property real from: -100
    property real to: 100
    property real value: 0

    signal sliderMoved(int index, real val)

    Layout.fillWidth: true
    spacing: 8

    Label {
        text: control.label
        color: "white"
        Layout.preferredWidth: 65
    }

    Slider {
        id: sliderControl
        Layout.fillWidth: true
        from: control.from
        to: control.to
        value: control.value
        onMoved: control.sliderMoved(control.paramIndex, value)
    }

    Label {
        text: sliderControl.value.toFixed(1)
        color: "white"
        Layout.preferredWidth: 38
        horizontalAlignment: Text.AlignRight
    }
}
