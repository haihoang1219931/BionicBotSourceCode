import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import diy 1.0

ApplicationWindow {
    id: root
    width: 860
    height: 760
    visible: true
    title: "Eilik Z-Axis (Yaw) Servo Simulator"
    color: "#1b1d23"

    // --- 4 Servo Angle Properties (in degrees) ---
    property real servoHead: 0       // Head yaw turn (-45 to +45 deg)
    property real servoBody: 0       // Body yaw turn (-35 to +35 deg)
    property real servoLeftArm: 0   // Left arm swing (-90 to 150 deg)
    property real servoRightArm: 0 // Right arm swing (-90 to 150 deg)

    property string touchHead: "Normal"
    property string touchBack: "Normal"
    property string touchBelly: "Normal"
    property string buttonHeart: "Normal"

    // --- Single Function to Update All Servo Angles ---
    function updateServoAngles(head, body, leftArm, rightArm) {
        root.servoHead = Math.max(-45, Math.min(45, head))
        root.servoBody = Math.max(-35, Math.min(35, body))
        root.servoLeftArm = Math.max(-90, Math.min(150, leftArm))
        root.servoRightArm = Math.max(-90, Math.min(150, rightArm))
    }

    function paramChanged(paramIndex, value) {
        mainProcess.setFaceParam(paramIndex,value)
    }

    function updateTouchState(head,back,belly,heart) {
        root.touchHead = head;
        root.touchBack = back;
        root.touchBelly = belly;
        root.buttonHeart = heart;
    }

    // Smooth servo motor easing
    Behavior on servoHead { NumberAnimation { duration: 350; easing.type: Easing.OutBack } }
    Behavior on servoBody { NumberAnimation { duration: 350; easing.type: Easing.OutQuad } }
    Behavior on servoLeftArm { NumberAnimation { duration: 300; easing.type: Easing.OutBack } }
    Behavior on servoRightArm { NumberAnimation { duration: 300; easing.type: Easing.OutBack } }

    // --- Control Buttons Calling updateServoAngles(head, body, leftArm, rightArm) ---
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 10
            Button {
                text: "Start"
                onClicked: mainProcess.startService();
            }
            Button {
                text: "Pause"
                onClicked: mainProcess.pause(true);
            }
            Button {
                text: "Go"
                onClicked: mainProcess.pause(false);
            }
            Slider {
                from: -45
                to: 45
                onValueChanged: root.servoHead = value
            }
            Slider {
                from: -30
                to: 30
                onValueChanged: root.servoBody = value
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 10
            CheckBox {
                id: cbxServos
                text: "Servos on"
                palette.windowText: "white"
                checked: true
            }
            ComboBox {
                id: cbxMode
                model: ["Auto","Bot Test","Emotion"]
            }
            ComboBox {
                id: cbxEmotion
                model: ["Start up",
                    "Normal Thick", "Normal Thin",
                    "Happy Smile", "Happy Laugh", "Happy Ex Laugh",
                    "Angry Eyes", "Angry Teeth", "Angry Gun",
                    "Upset Eyes", "Upset Mouth", "Upset Cry"]
            }
            Button {
                text: "Command"
                onClicked: {
                    console.log("Mode:"+cbxMode.currentIndex+":"+cbxMode.currentText)
                    console.log("Emotion:"+cbxEmotion.currentIndex+":"+cbxEmotion.currentText)
                    mainProcess.setEmotionMode(cbxMode.currentIndex);
                    mainProcess.setEmotion(cbxEmotion.currentIndex,cbxServos.checked);
                }
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 10
            Button {
                text: "Center"
                onClicked: root.updateServoAngles(0, 0, 15, 15)
            }
            Button {
                text: "Turn Left"
                onClicked: root.updateServoAngles(10, -10, 30, -10)
            }
            Button {
                text: "Turn Right"
                onClicked: root.updateServoAngles(-10, 10, -10, 30)
            }
            Button {
                text: "Left Arm"
                onClicked: root.updateServoAngles(0, 0, 90, 0)
            }
            Button {
                text: "Right Arm"
                onClicked: root.updateServoAngles(0, 0, 0, -90)
            }
            Button {
                text: "Head Scan"
                onClicked: root.updateServoAngles(42, -15, 95, -95)
            }
        }
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 10
            Button {
                text: "Head:" + root.touchHead
                onPressed: {
                    mainProcess.setButtonPress(Touch.TOUCH_HEAD,true);
                }
                onReleased: {
                    mainProcess.setButtonPress(Touch.TOUCH_HEAD,false);
                }
            }
            Button {
                text: "Back:" + root.touchBack
                onPressed: {
                    mainProcess.setButtonPress(Touch.TOUCH_BACK,true);
                }
                onReleased: {
                    mainProcess.setButtonPress(Touch.TOUCH_BACK,false);
                }
            }
            Button {
                text: "Belly:" + root.touchBelly
                onPressed: {
                    mainProcess.setButtonPress(Touch.TOUCH_BELLY,true);
                }
                onReleased: {
                    mainProcess.setButtonPress(Touch.TOUCH_BELLY,false);
                }
            }
            Button {
                text: "Heart:" + root.buttonHeart
                onPressed: {
                    mainProcess.setButtonPress(Touch.BUTTON_HEART,true);
                }
                onReleased: {
                    mainProcess.setButtonPress(Touch.BUTTON_HEART,false);
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 16

            // --- Robot Kinematic Structure ---
            Item {
                id: robotBase
                Layout.preferredWidth: 300
                Layout.preferredHeight: 360
                Layout.alignment: Qt.AlignVCenter

                // Fixed Base Pedestal
                Rectangle {
                    width: 140
                    height: 24
                    radius: 12
                    color: "#3a404d"
                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                }

                // Servo 2: Body Assembly (Rotates around vertical Z/Yaw axis)
                Item {
                    id: bodyJoint
                    width: 260
                    height: 320
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 20
                    anchors.horizontalCenter: parent.horizontalCenter

                    transform: Rotation {
                        origin.x: bodyJoint.width / 2
                        origin.y: bodyJoint.height / 2
                        axis { x: 0; y: 1; z: 0 }
                        angle: root.servoBody
                    }

                    // Servo 3: Left Arm
                    Rectangle {
                        width: 30
                        height: 100
                        radius: 15
                        color: "#cfd7e3"
                        z: root.servoBody > 0 ? 2 : -1
                        x: 28 - Math.sin(root.servoBody * Math.PI / 180) * 18
                        y: 165
                        transformOrigin: Item.Top
                        rotation: root.servoLeftArm
                    }

                    // Servo 4: Right Arm
                    Rectangle {
                        width: 30
                        height: 100
                        radius: 15
                        color: "#cfd7e3"
                        z: root.servoBody < 0 ? 2 : -1
                        x: 202 - Math.sin(root.servoBody * Math.PI / 180) * 18
                        y: 165
                        transformOrigin: Item.Top
                        rotation: -root.servoRightArm
                    }

                    // Torso Shell
                    Rectangle {
                        width: 150
                        height: 135
                        radius: 30
                        color: "#f4f6fa"
                        border.color: "#cbd2df"
                        border.width: 2
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 155
                        z: 0

                        Rectangle {
                            width: 28
                            height: 10
                            radius: 5
                            color: "#9aa5b8"
                            y: 45
                            x: (parent.width - width) / 2 + Math.sin(root.servoBody * Math.PI / 180) * 35
                        }
                    }

                    // Servo 1: Head Assembly
                    Item {
                        id: headJoint
                        width: 195
                        height: 145
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 15
                        z: 3

                        transform: Rotation {
                            origin.x: headJoint.width / 2
                            origin.y: headJoint.height / 2
                            axis { x: 0; y: 1; z: 0 }
                            angle: root.servoHead
                        }

                        Rectangle {
                            anchors.fill: parent
                            radius: 42
                            color: "white"
                            border.color: "#cbd2df"
                            border.width: 2
                        }

                        // OLED Face Visor
                        Rectangle {
                            width: 128
                            height: 64
                            color: "black"
                            y: (parent.height - height) / 2
                            x: (parent.width - width) / 2 + Math.sin(root.servoHead * Math.PI / 180) * 22
                            VideoRender {
                                id: videoRender
                                anchors.fill: parent
                            }
                        }
                    }
                }
            }

            // Main 2-Row Face Control Layout (No anchors here!)
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 12

                // ROW 1: Two Columns (Left Eye & Right Eye)
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 12

                    // Column 1: Left Eye
                    GroupBox {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        label: Label { text: "Left Eye"; color: "white"; font.bold: true }

                        ColumnLayout {
                            anchors.fill: parent
                            ParamSlider { label: "X";         paramIndex: FaceParams.EYE_LEFT_X;         onSliderMoved: root.paramChanged(paramIndex, val) }
                            ParamSlider { label: "Y";         paramIndex: FaceParams.EYE_LEFT_Y;         onSliderMoved: root.paramChanged(paramIndex, val) }
                            ParamSlider { label: "Width";     paramIndex: FaceParams.EYE_LEFT_W;     from: 0; to: 100; value: 50; onSliderMoved: root.paramChanged(paramIndex, val) }
                            ParamSlider { label: "Height";    paramIndex: FaceParams.EYE_LEFT_H;    from: 0; to: 100; value: 50; onSliderMoved: root.paramChanged(paramIndex, val) }
                            ParamSlider { label: "Lid Y";     paramIndex: FaceParams.EYE_LEFT_LID_Y;     onSliderMoved: root.paramChanged(paramIndex, val) }
                            ParamSlider { label: "Lid Angle"; paramIndex: FaceParams.EYE_LEFT_LID_ANGLE; from: -45; to: 45; onSliderMoved: root.paramChanged(paramIndex, val) }
                        }
                    }

                    // Column 2: Right Eye
                    GroupBox {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        label: Label { text: "Right Eye"; color: "white"; font.bold: true }

                        ColumnLayout {
                            anchors.fill: parent
                            ParamSlider { label: "X";         paramIndex: FaceParams.EYE_RIGHT_X;         onSliderMoved: root.paramChanged(paramIndex, val) }
                            ParamSlider { label: "Y";         paramIndex: FaceParams.EYE_RIGHT_Y;         onSliderMoved: root.paramChanged(paramIndex, val) }
                            ParamSlider { label: "Width";     paramIndex: FaceParams.EYE_RIGHT_W;     from: 0; to: 100; value: 50; onSliderMoved: root.paramChanged(paramIndex, val) }
                            ParamSlider { label: "Height";    paramIndex: FaceParams.EYE_RIGHT_H;    from: 0; to: 100; value: 50; onSliderMoved: root.paramChanged(paramIndex, val) }
                            ParamSlider { label: "Lid Y";     paramIndex: FaceParams.EYE_RIGHT_LID_Y;     onSliderMoved: root.paramChanged(paramIndex, val) }
                            ParamSlider { label: "Lid Angle"; paramIndex: FaceParams.EYE_RIGHT_LID_ANGLE; from: -45; to: 45; onSliderMoved: root.paramChanged(paramIndex, val) }
                        }
                    }
                }
                // ROW 2: Mouth Controls
                GroupBox {
                    Layout.fillWidth: true
                    label: Label { text: "Mouth"; color: "white"; font.bold: true }
                    ColumnLayout {
                        anchors.fill: parent
                        ParamSlider { label: "Mouth X"; paramIndex: FaceParams.MOUTH_X; onSliderMoved: root.paramChanged(paramIndex, val) }
                        ParamSlider { label: "Mouth Y"; paramIndex: FaceParams.MOUTH_Y; onSliderMoved: root.paramChanged(paramIndex, val) }
                        ParamSlider { label: "Mouth W"; paramIndex: FaceParams.MOUTH_W; from: 0; to: 100; onSliderMoved: root.paramChanged(paramIndex, val) }
                        ParamSlider { label: "Mouth H"; paramIndex: FaceParams.MOUTH_H; from: 0; to: 100; onSliderMoved: root.paramChanged(paramIndex, val) }
                    }
                }
            }
        }
    }
    MainProcess {
        id: mainProcess
        onListAngleChanged: {
            root.updateServoAngles(listAngle[0],
                                   listAngle[1],
                                   listAngle[2],
                                   listAngle[3]);
        }
        onListTouchChanged: {
            root.updateTouchState(listTouch[Touch.TOUCH_HEAD],
                                  listTouch[Touch.TOUCH_BACK],
                                  listTouch[Touch.TOUCH_BELLY],
                                  listTouch[Touch.BUTTON_HEART])
        }
    }
    Component.onCompleted: {
        mainProcess.setRender(videoRender);
    }
}
