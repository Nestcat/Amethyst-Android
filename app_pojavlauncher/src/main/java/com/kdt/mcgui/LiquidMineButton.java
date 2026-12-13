package com.kdt.mcgui;

import android.content.Context;
import android.util.AttributeSet;

import net.kdt.pojavlaunch.R;

public class LiquidMineButton extends MineButton {

    public LiquidMineButton(Context context, AttributeSet attrs) {
        super(context, attrs);
        setBackgroundResource(R.drawable.liquid_glass_button);
    }

    public LiquidMineButton(Context context) {
        super(context);
        setBackgroundResource(R.drawable.liquid_glass_button);
    }
}
