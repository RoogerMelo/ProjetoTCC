function BrandLockup({ size = 'md', tagline, variant = 'default' }) {
  const logoSrc = variant === 'light' ? '/logobranco.png' : '/logoverde.png';

  return (
    <div className={`brand-lockup brand-lockup--${size}`}>
      <img
        className="brand-lockup__logo"
        src={logoSrc}
        alt="FastLocker"
      />

      <span className="brand-lockup__text">
        {tagline && (
          <span className="brand-lockup__tagline">{tagline}</span>
        )}
      </span>
    </div>
  );
}

export default BrandLockup;
