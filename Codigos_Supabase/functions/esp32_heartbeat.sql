declare
    v_status_anterior public.status_dispositivo;
    v_dispositivo public.dispositivos%rowtype;
    v_registrar_evento boolean := false;
begin
    select status
    into v_status_anterior
    from public.dispositivos
    where id = p_dispositivo_id;

    if v_status_anterior is null then
        raise exception 'Dispositivo não encontrado: %', p_dispositivo_id;
    end if;

    update public.dispositivos
    set status = 'online',
        ultimo_contato_em = now(),
        mac_id = coalesce(p_mac_id, mac_id),
        rssi = coalesce(p_rssi, rssi),
        versao_firmware = coalesce(p_versao_firmware, versao_firmware),
        atualizado_em = now()
    where id = p_dispositivo_id
    returning * into v_dispositivo;

    if v_status_anterior is distinct from 'online' then
        v_registrar_evento := true;
    end if;

    if v_registrar_evento then
        insert into public.eventos (
            dispositivo_id,
            tipo,
            descricao,
            origem,
            diagnostico
        )
        values (
            p_dispositivo_id,
            'dispositivo_online',
            'Dispositivo voltou a ficar online.',
            'esp32',
            jsonb_build_object(
                'status_anterior', v_status_anterior,
                'status_atual', 'online',
                'rssi', p_rssi,
                'versao_firmware', p_versao_firmware,
                'diagnostico', coalesce(p_diagnostico, '{}'::jsonb)
            )
        );
    end if;

    return jsonb_build_object(
        'ok', true,
        'dispositivo_id', p_dispositivo_id,
        'status', 'online',
        'status_anterior', v_status_anterior,
        'evento_registrado', v_registrar_evento,
        'ultimo_contato_em', v_dispositivo.ultimo_contato_em,
        'rssi', v_dispositivo.rssi,
        'versao_firmware', v_dispositivo.versao_firmware
    );
end;
