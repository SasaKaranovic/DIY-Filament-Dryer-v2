// Shorthand for $( document ).ready()
$(function() {

    $('#btn_SavePIDSettings').on('click', function(){
        var kp = $("#input_kp").val();
        var ki = $("#input_ki").val();
        var kd = $("#input_kd").val();

        // Send
        $.ajax({
          url: "/api/v0/pid/set",
          type: "get", //send it through get method
          data: {
            p: kp,
            i: ki,
            d: kd,
          },
          timeout: 2000,
          success: function(response) {
            console.log(response);
            alert("PID values updated and applied!");
          },
          error: function(xhr) {
            console.log(xhr);
            alert("Error updating values. Please check console.");
          }
        });
    });

    $('a#pop-pid-calc').popover({
                trigger : 'click',
                placement : 'top',
                html: true,
                title : 'PID Calculation',
                content : 'We output PWM signal to the heater that can have duty between 0 and PWM_MAX_VALUE.<br>\
                        `Target temperature` - Either desired inside temperature, or maximum allowed heater temperature (whichever is lower). <br>\
                        T_current - Current measured temperature. <br>\
                        T_previous - Previously measured temperature.<br>\
                        T_delta - T_current - T_previous.<br>\
                        T_target - Current target temperature. <br>\
                        T_avg - Average temperature, sampled over last $ADC_HEATER_SAMPLES$ cycles.<br>\<br>\
                        PWM value is calculated as follows:<br>\
                        PWM_P = (T_target - T_current) * KP<br>\
                        PWM_I = (T_target - T_avg) * KI<br>\
                        PWM_D = (T_target - T_delta) * KD<br>\
                        PWM = PWM_P + PWM_I + PWM_D\
                        '
            });

    $('#btn_SaveTemperatureSettings').on('click', function(){
        var compensateIn = $("#input_in_temperature").val();
        var compensateOut = $("#input_out_temperature").val();

        // Send
        $.ajax({
          url: "/api/v0/compensation/temperature/set",
          type: "get", //send it through get method
          data: {
            temperatureIn: compensateIn,
            temperatureOut: compensateOut,
          },
          timeout: 2000,
          success: function(response) {
            console.log(response);
            alert("Temperature compensation values updated and applied!");
          },
          error: function(xhr) {
            console.log(xhr);
            alert("Error updating values. Please check console.");
          }
        });
    });

});
