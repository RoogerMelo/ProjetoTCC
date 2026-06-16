declare
    v_dispositivo public.dispositivos%rowtype;
    v_armario public.armarios%rowtype;
    v_tipo_evento public.tipo_evento;
begin
    select *
    into v_dispositivo
    from public.dispositivos
    where id = p_dispositivo_id;

    if v_dispositivo.id is null then
        raise exception 'Dispositivo não encontrado.';
    end if;

    select *
    into v_armario
    from public.armarios
    where id = p_armario_id;

    if v_armario.id is null then
        raise exception 'Armário não encontrado.';
    end if;

    if v_armario.localizacao_id <> v_dispositivo.localizacao_id then
        raise exception 'Armário e dispositivo pertencem a localizações diferentes.';
    end if;

    update public.dispositivos
    set status = 'online',
        ultimo_contato_em = now(),
        rssi = coalesce(p_rssi, rssi)
    where id = p_dispositivo_id;

    update public.armarios
    set estado_fisico = p_estado_fisico,
        ultimo_estado_fisico_em = now()
    where id = p_armario_id;

    if p_estado_fisico = 'fechado' then
        v_tipo_evento := 'fechamento_detectado';
    elsif p_estado_fisico = 'erro' then
        v_tipo_evento := 'retorno_fisico_incoerente';
    else
        v_tipo_evento := 'diagnostico';
    end if;

    insert into public.eventos (
        armario_id,
        dispositivo_id,
        tipo,
        descricao,
        origem,
        diagnostico
    )
    values (
        p_armario_id,
        p_dispositivo_id,
        v_tipo_evento,
        'Estado físico atualizado pelo ESP32.',
        'esp32',
        jsonb_build_object(
            'estado_fisico', p_estado_fisico,
            'diagnostico', coalesce(p_diagnostico, '{}'::jsonb)
        )
    );

    return jsonb_build_object(
        'ok', true,
        'armario_id', p_armario_id,
        'dispositivo_id', p_dispositivo_id,
        'estado_fisico', p_estado_fisico
    );
end;
