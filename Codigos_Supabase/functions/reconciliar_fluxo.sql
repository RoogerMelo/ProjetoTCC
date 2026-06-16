declare
    v_usuario_id uuid;
    v_evento_id uuid;
begin
    if p_sessao_id is not null then
        select usuario_id
        into v_usuario_id
        from public.sessoes
        where id = p_sessao_id;
    end if;

    insert into public.eventos (
        armario_id,
        usuario_id,
        sessao_id,
        comando_id,
        dispositivo_id,
        tipo,
        descricao,
        origem,
        diagnostico,
        criado_local_em,
        sincronizado_em
    )
    values (
        p_armario_id,
        v_usuario_id,
        p_sessao_id,
        p_comando_id,
        p_dispositivo_id,
        p_tipo,
        p_descricao,
        'esp32',
        coalesce(p_diagnostico, '{}'::jsonb),
        p_criado_local_em,
        now()
    )
    returning id into v_evento_id;

    update public.dispositivos
    set status = 'online',
        ultimo_contato_em = now()
    where id = p_dispositivo_id;

    return jsonb_build_object(
        'ok', true,
        'evento_id', v_evento_id,
        'sincronizado_em', now()
    );
end;
