};

// Spaceホールド: 数字・計算記号・矢印。ESC は右親指「-」位置
layer_2 {
bindings = <
&trans &trans &trans &trans &trans &trans &trans &trans &trans &trans &trans &trans
&trans &kp N1 &kp N2 &kp N3 &kp N4 &kp N5 &kp N6 &kp N7 &kp N8 &kp N9 &kp N0 &trans
&trans &trans &kp KP_PLUS &kp MINUS &kp LS(N8) &kp FSLH &trans &trans &kp LEFT &kp DOWN &kp UP &kp RIGHT &trans &trans
&trans &trans &kp EQUAL &kp DOT &kp BSLH &kp LS(N4) &trans &trans &trans &trans &trans &trans &trans &trans
&trans &trans &trans &trans &trans &trans &trans &trans &trans &trans &trans &trans &kp ESC &trans
>;
};

// Enterホールド: Shift数字・Fキー・括弧記号。F11/F12 は右親指 = / - 位置
layer_3 {
bindings = <
&trans &trans &trans &trans &trans &trans &trans &trans &trans &trans &trans &trans
&trans &kp LS(N1) &kp LS(N2) &kp LS(N3) &kp LS(N4) &kp LS(N5) &kp LS(N6) &kp LS(N7) &kp LS(N8) &kp LS(N9) &kp LS(N0) &trans
&trans &kp F1 &kp F2 &kp F3 &kp F4 &kp F5 &trans &trans &kp LS(GRAVE) &kp LS(SQT) &kp LS(LBKT) &kp LS(RBKT) &kp LS(BSLH) &trans
&trans &kp F6 &kp F7 &kp F8 &kp F9 &kp F10 &trans &trans &kp GRAVE &kp SQT &kp LBKT &kp RBKT &kp BSLH &trans
&trans &trans &trans &trans &trans &trans &trans &trans &trans &none &none &kp F11 &kp F12 &trans
>;
};
};
};

// レイヤー1と2の間トラックボールを縦スクロールにする
// （横成分は zip_x_scaler 0 1 で殺す。感度は zip_scroll_scaler、1/8→1/12 に調整済み）
&pointing_listener {
scroll_layers {
layers = <1 2>;
input-processors = <&zip_xy_transform (INPUT_TRANSFORM_X_INVERT | INPUT_TRANSFORM_Y_INVERT)>,
<&zip_x_scaler 0 1>,
<&zip_xy_to_scroll_mapper>,
<&zip_scroll_scaler 1 12>;
};
};
