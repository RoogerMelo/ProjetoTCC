declare
    v_dispositivo public.dispositivos%rowtype;
    v_comando public.comandos%rowtype;
    v_armario public.armarios%rowtype;
    v_sensor_id_esperado integer;
begin
    update public.dispositivos
    set status = 'online',
        ultimo_contato_em = now(),
        mac_id = coalesce(p_mac_id, mac_id),
        rssi = coalesce(p_rssi, rssi),
        versao_firmware = coalesce(p_versao_firmware, versao_firmware)
    where id = p_dispositivo_id
    returning * into v_dispositivo;

    if v_dispositivo.id is null then
        raise exception 'Dispositivo não encontrado: %', p_dispositivo_id;
    end if;

    update public.comandos
    set status = 'expirado',
        mensagem_erro = 'Comando expirado antes de ser assumido pelo ESP32.'
    where dispositivo_id = p_dispositivo_id
      and status = 'pendente'
      and expira_em is not null
      and expira_em < now();

    select c.*
    into v_comando
    from public.comandos c
    where c.dispositivo_id = p_dispositivo_id
      and c.status = 'pendente'
      and (c.expira_em is null or c.expira_em >= now())
    order by c.criado_em asc
    limit 1
    for update skip locked;

    if v_comando.id is null then
        return jsonb_build_object(
            'ok', true,
            'tem_comando', false,
            'mensagem', 'Nenhum comando pendente.'
        );
    end if;

    select *
    into v_armario
    from public.armarios
    where id = v_comando.armario_id;

    if v_armario.id is null then
        raise exception 'Armário do comando não encontrado.';
    end if;

    if v_armario.dispositivo_id is distinct from p_dispositivo_id then
        raise exception 'Comando pertence a armário não vinculado a este dispositivo.';
    end if;

    if v_armario.locker_local_id is null then
        raise exception 'Armário sem locker_local_id configurado.';
    end if;

    select b.sensor_id
    into v_sensor_id_esperado
    from public.sessoes s
    join public.biometrias b on b.id = s.biometria_id
    where s.id = v_comando.sessao_id
    limit 1;

    update public.comandos
    set status = 'em_execucao',
    atualizado_em = now()
    where id = v_comando.id
    returning * into v_comando;

    insert into public.eventos (
        armario_id,
        usuario_id,
        sessao_id,
        comando_id,
        dispositivo_id,
        tipo,
        descricao,
        origem
    )
    values (
        v_comando.armario_id,
        v_comando.usuario_id,
        v_comando.sessao_id,
        v_comando.id,
        v_comando.dispositivo_id,
        'comando_recebido',
        'ESP32 assumiu comando para execução.',
        'esp32'
    );

    return jsonb_build_object(
        'ok', true,
        'tem_comando', true,
        'comando', jsonb_build_object(
            'id', v_comando.id,
            'tipo', v_comando.tipo,
            'status', v_comando.status,
            'armario_id', v_comando.armario_id,
            'usuario_id', v_comando.usuario_id,
            'sessao_id', v_comando.sessao_id,
            'dispositivo_id', v_comando.dispositivo_id,
            'locker_local_id', v_armario.locker_local_id,
            'sensor_id_esperado', v_sensor_id_esperado,
            'tentativas', v_comando.tentativas,
            'max_tentativas', v_comando.max_tentativas,
            'payload', v_comando.payload
                || jsonb_build_object(
                    'locker_local_id', v_armario.locker_local_id,
                    'sensor_id_esperado', v_sensor_id_esperado
                )
        )
    );
end;
