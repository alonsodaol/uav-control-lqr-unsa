% Ejecutar en MATLAB con el ESP32 de prueba conectado solo por USB.
crear_modelo_hil;
resultado=sim(modelo);
save('resultado_hil.mat','resultado','hil_plazos','masa','x','y','I','pendiente','kappa');
analizar_hil;
